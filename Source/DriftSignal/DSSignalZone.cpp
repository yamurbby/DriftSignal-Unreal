// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSSignalZone.h"
#include "DSLookMaterials.h"
#include "DSClarityMath.h"
#include "DSDriftComponent.h"
#include "DSProceduralRadio.h"
#include "DSSignalData.h"
#include "DSSignalSubsystem.h"
#include "DSVehiclePawn.h"
#include "DriftSignal.h"
#include "DriftSignalPlayerController.h"
#include "Components/AudioComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "CollisionQueryParams.h"
#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

ADSSignalZone::ADSSignalZone()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;

	Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
	SetRootComponent(Trigger);
	Trigger->SetSphereRadius(Radius);
	Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Trigger->SetCollisionObjectType(ECC_WorldDynamic);
	Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	Trigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Trigger->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Overlap);
	Trigger->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Overlap);
	Trigger->SetGenerateOverlapEvents(true);

	BeaconMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Beacon"));
	BeaconMesh->SetMobility(EComponentMobility::Movable);
	BeaconMesh->SetupAttachment(Trigger);
	BeaconMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BeaconMesh->SetCastShadow(false);
	BeaconMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 3000.0f));
	BeaconMesh->SetRelativeScale3D(FVector(1.0f, 1.0f, 60.0f));

	auto MakeRing = [this](const TCHAR* Name)
	{
		UInstancedStaticMeshComponent* Ring = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		Ring->SetMobility(EComponentMobility::Movable);
		Ring->SetupAttachment(Trigger);
		Ring->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Ring->SetCastShadow(false);
		return Ring;
	};
	BoundaryRing = MakeRing(TEXT("BoundaryRing"));
	InnerRing = MakeRing(TEXT("InnerRing"));

	BeaconLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BeaconLight"));
	BeaconLight->SetupAttachment(Trigger);
	BeaconLight->SetMobility(EComponentMobility::Movable);
	BeaconLight->SetCastShadows(false);
	BeaconLight->SetIntensityUnits(ELightUnits::Candelas);
	BeaconLight->SetIntensity(BeaconLightCandelas);
	BeaconLight->SetAttenuationRadius(BeaconLightRadiusMeters * 100.0f);
	BeaconLight->SetRelativeLocation(FVector(0.0f, 0.0f, 80.0f));

	StaticAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("StaticAudio"));
	StaticAudio->SetupAttachment(Trigger);
	StaticAudio->bAutoActivate = false;
	StaticAudio->bAllowSpatialization = true;

	ClearAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("ClearAudio"));
	ClearAudio->SetupAttachment(Trigger);
	ClearAudio->bAutoActivate = false;
	ClearAudio->bAllowSpatialization = true;

	RadioAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("RadioAudio"));
	RadioAudio->SetupAttachment(Trigger);
	RadioAudio->bAutoActivate = false;
	RadioAudio->bAllowSpatialization = false;
}

void ADSSignalZone::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (Trigger != nullptr)
	{
		Trigger->SetSphereRadius(Radius);
	}
	PlaceBeaconOnRim();
	BuildBoundaryRings();
	RefreshBeacon();
}

void ADSSignalZone::BeginPlay()
{
	Super::BeginPlay();
	Trigger->SetSphereRadius(Radius);
	PlaceBeaconOnRim();
	BuildBoundaryRings();

	if (SignalData != nullptr)
	{
		StaticAudio->SetSound(SignalData->StaticSound);
		ClearAudio->SetSound(SignalData->ClearSound);
	}

	if (!UsesAssetAudio())
	{
		Radio = NewObject<UDSProceduralRadio>(this);
	}

	if (UDSSignalSubsystem* Signals = GetWorld()->GetSubsystem<UDSSignalSubsystem>())
	{
		Signals->RegisterZone(this);
		if (Signals->IsLocked(GetSignalId()))
		{
			bLocked = true;
			Clarity = 1.0f;
		}
	}

	RefreshBeacon();
}

void ADSSignalZone::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Radio != nullptr)
	{
		Radio->Stop();
	}
	if (UDSSignalSubsystem* Signals = GetWorld() != nullptr ? GetWorld()->GetSubsystem<UDSSignalSubsystem>() : nullptr)
	{
		Signals->ClearObservedSignal(GetSignalId());
		Signals->UnregisterZone(this);
	}
	Super::EndPlay(EndPlayReason);
}

bool ADSSignalZone::AllowsTransmission() const
{
	const UWorld* World = GetWorld();
	if (World == nullptr || World->IsPaused())
	{
		return false;
	}

	const APlayerController* Controller = World->GetFirstPlayerController();
	const ADriftSignalPlayerController* Menu = Cast<ADriftSignalPlayerController>(Controller);
	return Menu == nullptr || Menu->GetMenuMode() == EDSMenuMode::Playing;
}

void ADSSignalZone::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UWorld* World = GetWorld();
	if (World == nullptr || Trigger == nullptr)
	{
		return;
	}

	UDSSignalSubsystem* Signals = World->GetSubsystem<UDSSignalSubsystem>();
	if (!AllowsTransmission())
	{
		Silence();
		if (Signals != nullptr)
		{
			Signals->ClearObservedSignal(GetSignalId());
		}
		return;
	}

	if (SignalData == nullptr)
	{
		Silence();
		if (Signals != nullptr)
		{
			Signals->ClearObservedSignal(GetSignalId());
		}
		return;
	}

	ADSVehiclePawn* Player = FindPlayerInside();
	if (Player == nullptr)
	{
		bWasSpinning = false;
		if (Signals != nullptr)
		{
			Signals->ClearObservedSignal(GetSignalId());
		}
		if (UsesAssetAudio() && StaticAudio != nullptr && ClearAudio != nullptr)
		{
			if (StaticAudio->IsPlaying())
			{
				StaticAudio->Stop();
			}
			if (!bLocked && ClearAudio->IsPlaying())
			{
				ClearAudio->Stop();
			}
		}
		UpdateProceduralRadio(DeltaSeconds);
		return;
	}

	const UDSDriftComponent* Drift = Player->Drift.Get();
	const bool bLastBlocked = SignalData->bIsLastTransmission && (Signals == nullptr || !Signals->CanLockZone(this));
	if (!bLocked && Drift != nullptr && !bLastBlocked)
	{
		FDSClarityInput Input;
		Input.DeltaTime = DeltaSeconds;
		Input.bIsDrifting = Drift->bIsDrifting;
		Input.bIsSpinning = Drift->bIsSpinning;
		Input.CurrentBand = Drift->CurrentBand;
		Input.RequiredBand = SignalData->RequiredBand;
		Input.LockSeconds = SignalData->LockSeconds;
		Input.DecayPerSecond = SignalData->ClarityDecayPerSecond;
		Input.WrongBandRate = SignalData->WrongBandRate;
		Input.SpinPenalty = SignalData->SpinPenalty;
		Input.bSpinStarted = Drift->bIsSpinning && !bWasSpinning;
		bWasSpinning = Drift->bIsSpinning;
		Clarity = FDSClarityMath::Step(Clarity, Input);
		if (Clarity >= 1.0f)
		{
			Lock();
		}
	}

	if (Signals != nullptr)
	{
		if (Signals->IsClosestOccupiedZone(this, Player))
		{
			Signals->SetObservedSignal(GetSignalId(), Clarity);
		}
		else
		{
			Signals->ClearObservedSignal(GetSignalId());
		}
	}
	if (UsesAssetAudio())
	{
		ApplyAudio();
	}
	UpdateProceduralRadio(DeltaSeconds);
	DrawSignalDebug();
}

FName ADSSignalZone::GetSignalId() const
{
	return SignalData != nullptr ? SignalData->SignalId : NAME_None;
}

ADSVehiclePawn* ADSSignalZone::FindPlayerInside() const
{
	if (Trigger == nullptr)
	{
		return nullptr;
	}

	TArray<AActor*> Overlapping;
	Trigger->GetOverlappingActors(Overlapping, ADSVehiclePawn::StaticClass());
	for (AActor* Actor : Overlapping)
	{
		if (ADSVehiclePawn* Vehicle = Cast<ADSVehiclePawn>(Actor))
		{
			if (IsValid(Vehicle))
			{
				return Vehicle;
			}
		}
	}
	return nullptr;
}

bool ADSSignalZone::ContainsActor(const AActor* Actor) const
{
	return Actor != nullptr && Trigger != nullptr && Trigger->IsOverlappingActor(Actor);
}

void ADSSignalZone::Silence()
{
	if (Radio != nullptr)
	{
		Radio->Stop();
	}
	if (StaticAudio != nullptr && StaticAudio->IsPlaying())
	{
		StaticAudio->Stop();
	}
	if (ClearAudio != nullptr && ClearAudio->IsPlaying())
	{
		ClearAudio->Stop();
	}
}

void ADSSignalZone::RefreshBeacon()
{
	if (BeaconMesh != nullptr && BeaconMesh->GetStaticMesh() == nullptr)
	{
		if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
		{
			BeaconMesh->SetStaticMesh(Cube);
		}
	}

	if (BeaconMaterial == nullptr && BeaconMesh != nullptr)
	{
		if (UMaterialInterface* Base = DSLook::LoadEmissiveMaterial())
		{
			BeaconMaterial = UMaterialInstanceDynamic::Create(Base, this);
			BeaconMesh->SetMaterial(0, BeaconMaterial);
		}
		else
		{
			UE_LOG(LogDriftSignal, Warning, TEXT("Beacon could not load M_DS_Neon or EmissiveMeshMaterial. The point light still changes color."));
		}
	}

	const FLinearColor Color = bLocked
		? FLinearColor(0.20f, 0.62f, 1.0f)
		: FLinearColor(1.0f, 0.42f, 0.08f);
	if (BeaconMaterial != nullptr)
	{
		BeaconMaterial->SetVectorParameterValue(TEXT("Color"), Color * BeaconEmissiveScale);
	}
	if (BeaconLight != nullptr)
	{
		BeaconLight->SetLightColor(Color);
		BeaconLight->SetIntensityUnits(ELightUnits::Candelas);
		BeaconLight->SetIntensity(BeaconLightCandelas);
		BeaconLight->SetAttenuationRadius(BeaconLightRadiusMeters * 100.0f);
	}
	if (BoundaryMaterial != nullptr)
	{
		BoundaryMaterial->SetVectorParameterValue(TEXT("Color"), Color * RingEmissiveScale);
	}
	if (InnerMaterial != nullptr)
	{
		InnerMaterial->SetVectorParameterValue(TEXT("Color"), Color * (RingEmissiveScale * 0.35f));
	}
}

void ADSSignalZone::PlaceBeaconOnRim()
{
	const float Edge = FMath::Max(Radius - 50.0f, 0.0f);
	if (BeaconMesh != nullptr)
	{
		BeaconMesh->SetRelativeLocation(FVector(Edge, 0.0f, 3000.0f));
	}
	if (BeaconLight != nullptr)
	{
		BeaconLight->SetRelativeLocation(FVector(Edge, 0.0f, 80.0f));
	}
}

void ADSSignalZone::AddRing(UInstancedStaticMeshComponent* Mesh, float RadiusCm, float RadialMeters, float GroundZ)
{
	if (Mesh == nullptr || RadiusCm < 100.0f)
	{
		return;
	}

	const float CircumferenceM = 2.0f * UE_PI * (RadiusCm / 100.0f);
	const int32 Count = FMath::Clamp(FMath::RoundToInt(CircumferenceM / 4.0f), 24, 96);
	const float LengthM = (CircumferenceM / static_cast<float>(Count)) * 1.08f;
	const float HeightM = 0.2f;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Angle = (2.0f * UE_PI * static_cast<float>(Index)) / static_cast<float>(Count);
		const FVector Center(FMath::Cos(Angle) * RadiusCm, FMath::Sin(Angle) * RadiusCm, GroundZ);
		const FRotator Rotation(0.0f, FMath::RadiansToDegrees(Angle) + 90.0f, 0.0f);
		Mesh->AddInstance(FTransform(Rotation, Center, FVector(LengthM, RadialMeters, HeightM)), false);
	}
}

void ADSSignalZone::BuildBoundaryRings()
{
	if (BoundaryRing == nullptr || InnerRing == nullptr)
	{
		return;
	}

	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	// M_DS_Neon carries the instanced-static-mesh usage flag. The engine fallback does not and warns once.
	UMaterialInterface* Base = DSLook::LoadEmissiveMaterial();
	if (Cube == nullptr)
	{
		return;
	}

	auto Prepare = [Cube, Base, this](UInstancedStaticMeshComponent* Mesh, TObjectPtr<UMaterialInstanceDynamic>& Material)
	{
		Mesh->ClearInstances();
		Mesh->SetStaticMesh(Cube);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (Material == nullptr && Base != nullptr)
		{
			Material = UMaterialInstanceDynamic::Create(Base, this);
			Mesh->SetMaterial(0, Material);
		}
	};
	Prepare(BoundaryRing, BoundaryMaterial);
	Prepare(InnerRing, InnerMaterial);

	float GroundZ = 15.0f;
	if (const UWorld* World = GetWorld())
	{
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(DSSignalRing), false, this);
		const FVector Origin = GetActorLocation();
		if (World->LineTraceSingleByChannel(Hit, Origin + FVector(0.0f, 0.0f, 300.0f), Origin - FVector(0.0f, 0.0f, 8000.0f), ECC_WorldStatic, Params))
		{
			GroundZ = (Hit.ImpactPoint.Z - Origin.Z) + 10.0f;
		}
	}

	AddRing(BoundaryRing, Radius, 1.4f, GroundZ);
	AddRing(InnerRing, Radius * 0.5f, 0.8f, GroundZ);
}

bool ADSSignalZone::UsesAssetAudio() const
{
	return SignalData != nullptr && (SignalData->StaticSound != nullptr || SignalData->ClearSound != nullptr);
}

void ADSSignalZone::UpdateProceduralRadio(float DeltaSeconds)
{
	if (UsesAssetAudio() || Radio == nullptr || RadioAudio == nullptr)
	{
		return;
	}

	float Volume = 0.0f;
	if (const APlayerController* Controller = GetWorld()->GetFirstPlayerController())
	{
		if (const APawn* Pawn = Controller->GetPawn())
		{
			const float Distance = FVector::Dist(Pawn->GetActorLocation(), GetActorLocation());
			const float Falloff = FMath::Max(Radius * 1.25f, 100.0f);
			const float Near = FMath::Clamp(1.0f - (Distance / Falloff), 0.0f, 1.0f);
			Volume = Near * Near;
		}
	}

	if (!Radio->IsRunning() && Volume > 0.01f)
	{
		Radio->Start(RadioAudio, GetSignalId());
	}
	Radio->Update(DeltaSeconds, Clarity, Volume);
}

void ADSSignalZone::ApplyAudio()
{
	if (StaticAudio == nullptr || ClearAudio == nullptr || SignalData == nullptr)
	{
		return;
	}

	if (bLocked)
	{
		if (StaticAudio->IsPlaying())
		{
			StaticAudio->Stop();
		}
		ClearAudio->SetVolumeMultiplier(1.0f);
		if (SignalData->ClearSound != nullptr && !ClearAudio->IsPlaying())
		{
			ClearAudio->Play();
		}
		return;
	}

	StaticAudio->SetVolumeMultiplier(1.0f - Clarity);
	ClearAudio->SetVolumeMultiplier(Clarity);
	if (SignalData->StaticSound != nullptr && !StaticAudio->IsPlaying())
	{
		StaticAudio->Play();
	}
	if (SignalData->ClearSound != nullptr && Clarity > 0.0f && !ClearAudio->IsPlaying())
	{
		ClearAudio->Play();
	}
	if (Clarity <= 0.0f && ClearAudio->IsPlaying())
	{
		ClearAudio->Stop();
	}
}

void ADSSignalZone::DrawSignalDebug() const
{
	if (GEngine == nullptr || SignalData == nullptr)
	{
		return;
	}

	// The radio HUD already shows the band and clarity. This green line is for ds.DriftDebug 1 only.
	static IConsoleVariable* DriftDebug = IConsoleManager::Get().FindConsoleVariable(TEXT("ds.DriftDebug"));
	if (DriftDebug == nullptr || DriftDebug->GetInt() == 0)
	{
		return;
	}

	const TCHAR* BandName = TEXT("None");
	switch (SignalData->RequiredBand)
	{
	case EDSDriftBand::Shallow: BandName = TEXT("SHALLOW"); break;
	case EDSDriftBand::Mid: BandName = TEXT("MID"); break;
	case EDSDriftBand::Deep: BandName = TEXT("DEEP"); break;
	default: break;
	}

	const FString Message = FString::Printf(
		TEXT("DS v11 SIGNAL %s need %s clarity %d%%"),
		*SignalData->DisplayName.ToString(),
		BandName,
		FMath::RoundToInt(Clarity * 100.0f));
	GEngine->AddOnScreenDebugMessage(0xD51F9, 0.0f, FColor::Green, Message);
}

void ADSSignalZone::SetLockedState(bool bNowLocked)
{
	bLocked = bNowLocked;
	Clarity = bNowLocked ? 1.0f : 0.0f;
	if (!bNowLocked)
	{
		Silence();
	}
	RefreshBeacon();
}

void ADSSignalZone::Lock()
{
	if (bLocked)
	{
		return;
	}

	bLocked = true;
	Clarity = 1.0f;
	if (Radio != nullptr && !UsesAssetAudio())
	{
		Radio->BeginChirp();
	}
	RefreshBeacon();
	OnSignalLocked.Broadcast(GetSignalId());
	if (UDSSignalSubsystem* Signals = GetWorld()->GetSubsystem<UDSSignalSubsystem>())
	{
		Signals->NotifyLocked(GetSignalId());
	}
}
