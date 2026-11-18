// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSSignalZone.h"
#include "DSClarityMath.h"
#include "DSDriftComponent.h"
#include "DSProceduralRadio.h"
#include "DSSignalData.h"
#include "DSSignalSubsystem.h"
#include "DSVehiclePawn.h"
#include "DriftSignal.h"
#include "DriftSignalPlayerController.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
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
	BeaconMesh->SetupAttachment(Trigger);
	BeaconMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BeaconMesh->SetCastShadow(false);
	BeaconMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 3000.0f));
	BeaconMesh->SetRelativeScale3D(FVector(1.0f, 1.0f, 60.0f));

	BeaconLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BeaconLight"));
	BeaconLight->SetupAttachment(Trigger);
	BeaconLight->SetMobility(EComponentMobility::Movable);
	BeaconLight->SetCastShadows(false);
	BeaconLight->SetIntensity(12000.0f);
	BeaconLight->SetAttenuationRadius(5000.0f);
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
	RefreshBeacon();
}

void ADSSignalZone::BeginPlay()
{
	Super::BeginPlay();
	Trigger->SetSphereRadius(Radius);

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
		if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial")))
		{
			BeaconMaterial = UMaterialInstanceDynamic::Create(Base, this);
			BeaconMesh->SetMaterial(0, BeaconMaterial);
		}
		else
		{
			UE_LOG(LogDriftSignal, Warning, TEXT("Beacon could not load EmissiveMeshMaterial. The point light still changes color."));
		}
	}

	const FLinearColor Color = bLocked
		? FLinearColor(0.20f, 0.62f, 1.0f)
		: FLinearColor(1.0f, 0.42f, 0.08f);
	if (BeaconMaterial != nullptr)
	{
		BeaconMaterial->SetVectorParameterValue(TEXT("Color"), Color);
	}
	if (BeaconLight != nullptr)
	{
		BeaconLight->SetLightColor(Color);
	}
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
