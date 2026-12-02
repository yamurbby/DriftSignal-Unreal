// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSSignalZone.h"
#include "DSLookMaterials.h"
#include "DSClarityMath.h"
#include "DSDriftComponent.h"
#include "DSProceduralRadio.h"
#include "DSSignalData.h"
#include "DSSignalScanSettings.h"
#include "DSSignalSubsystem.h"
#include "DSVehiclePawn.h"
#include "DriftSignal.h"
#include "DriftSignalPlayerController.h"
#include "Camera/PlayerCameraManager.h"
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

namespace DSZone
{
	constexpr float Cm = 100.0f;
	const TCHAR* CubePath = TEXT("/Engine/BasicShapes/Cube.Cube");
	const TCHAR* ColorParam = TEXT("Color");

	float Smooth(float X)
	{
		X = FMath::Clamp(X, 0.0f, 1.0f);
		return X * X * (3.0f - 2.0f * X);
	}
}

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

	auto MakeMesh = [this](const TCHAR* Name)
	{
		UStaticMeshComponent* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetupAttachment(Trigger);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCastShadow(false);
		return Mesh;
	};
	AntennaPole = MakeMesh(TEXT("AntennaPole"));
	AntennaLamp = MakeMesh(TEXT("AntennaLamp"));

	BoundaryRing = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("BoundaryRing"));
	BoundaryRing->SetMobility(EComponentMobility::Movable);
	BoundaryRing->SetupAttachment(Trigger);
	BoundaryRing->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BoundaryRing->SetCastShadow(false);

	AntennaLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("AntennaLight"));
	AntennaLight->SetupAttachment(Trigger);
	AntennaLight->SetMobility(EComponentMobility::Movable);
	AntennaLight->SetCastShadows(false);
	AntennaLight->SetIntensityUnits(ELightUnits::Candelas);
	AntennaLight->SetIntensity(0.0f);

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

	FragmentAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("FragmentAudio"));
	FragmentAudio->SetupAttachment(Trigger);
	FragmentAudio->bAutoActivate = false;
	FragmentAudio->bAllowSpatialization = false;
}

const UDSSignalScanSettings& ADSSignalZone::Settings() const
{
	return ScanSettings != nullptr ? *ScanSettings : *GetDefault<UDSSignalScanSettings>();
}

void ADSSignalZone::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (Trigger != nullptr)
	{
		Trigger->SetSphereRadius(Radius);
	}
	FindGround();
	BuildAntenna();
	BuildBoundary();
	ApplyRevealLook();
}

void ADSSignalZone::BeginPlay()
{
	Super::BeginPlay();
	Trigger->SetSphereRadius(Radius);

	if (bDisplayOnly)
	{
		Trigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Trigger->SetGenerateOverlapEvents(false);
		FindGround();
		BuildAntenna();
		BuildBoundary();
		ApplyRevealLook();
		return;
	}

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

	FindGround();
	BuildAntenna();
	BuildBoundary();
	BuildZoneLights();
	if (bLocked)
	{
		bScanned = true;
		RevealAlpha = 1.0f;
	}
	ApplyRevealLook();
}

void ADSSignalZone::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Radio != nullptr)
	{
		Radio->Stop();
	}
	if (UDSSignalSubsystem* Signals = (GetWorld() != nullptr && !bDisplayOnly) ? GetWorld()->GetSubsystem<UDSSignalSubsystem>() : nullptr)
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

	UpdateAntenna(DeltaSeconds);
	UpdateReveal(DeltaSeconds);
	if (bDisplayOnly)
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

	// With auto scan on, entering the zone starts the reveal; no key press is needed.
	if (!bScanned && !bLocked && Settings().bAutoScanOnEnter)
	{
		BeginScan();
	}

	// Clarity only moves once the zone has been scanned.
	const UDSDriftComponent* Drift = Player->Drift.Get();
	const bool bLastBlocked = IsSignalTooWeak();
	if (!bLocked && bScanned && Drift != nullptr && !bLastBlocked)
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

FText ADSSignalZone::GetScanPrompt() const
{
	return Settings().ScanPrompt;
}

bool ADSSignalZone::IsSignalTooWeak() const
{
	if (bLocked || SignalData == nullptr || !SignalData->bIsLastTransmission)
	{
		return false;
	}
	const UDSSignalSubsystem* Signals = GetWorld() != nullptr ? GetWorld()->GetSubsystem<UDSSignalSubsystem>() : nullptr;
	return Signals == nullptr || !Signals->CanLockZone(this);
}

FText ADSSignalZone::GetWeakSignalPrompt() const
{
	const UDSSignalSubsystem* Signals = GetWorld() != nullptr ? GetWorld()->GetSubsystem<UDSSignalSubsystem>() : nullptr;
	const int32 Left = Signals != nullptr ? Signals->GetSignalsLeftBefore(this) : 0;
	return FText::FormatNamed(Settings().WeakSignalPrompt, TEXT("Left"), FText::AsNumber(Left));
}

bool ADSSignalZone::BeginScan()
{
	if (bScanned || bLocked || IsSignalTooWeak() || FindPlayerInside() == nullptr)
	{
		return false;
	}
	bScanned = true;
	RevealAlpha = 0.0f;
	ShownSegments = 0;
	if (BoundaryRing != nullptr)
	{
		BoundaryRing->ClearInstances();
	}
	UE_LOG(LogDriftSignal, Log, TEXT("Scan started at %s."), *GetSignalId().ToString());
	return true;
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

bool ADSSignalZone::IsFragmentPlaying() const
{
	return FragmentAudio != nullptr && FragmentAudio->IsPlaying();
}

void ADSSignalZone::PlayLockFragment()
{
	if (FragmentAudio == nullptr || SignalData == nullptr || SignalData->LockFragment == nullptr)
	{
		return;
	}

	const UDSSignalScanSettings& S = Settings();
	FragmentAudio->SetSound(SignalData->LockFragment);
	FragmentAudio->SetVolumeMultiplier(S.FragmentVolume);
	FragmentAudio->SetHighPassFilterEnabled(S.FragmentHighPassHz > 0.0f);
	if (S.FragmentHighPassHz > 0.0f)
	{
		FragmentAudio->SetHighPassFilterFrequency(S.FragmentHighPassHz);
	}
	FragmentAudio->SetLowPassFilterEnabled(S.FragmentLowPassHz > 0.0f);
	if (S.FragmentLowPassHz > 0.0f)
	{
		FragmentAudio->SetLowPassFilterFrequency(S.FragmentLowPassHz);
	}
	FragmentAudio->Play();
}

FLinearColor ADSSignalZone::ZoneColor() const
{
	return bLocked ? Settings().LockedColor : Settings().SignalColor;
}

void ADSSignalZone::FindGround()
{
	GroundZ = 15.0f;
	if (const UWorld* World = GetWorld())
	{
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(DSSignalGround), false, this);
		const FVector Origin = GetActorLocation();
		if (World->LineTraceSingleByChannel(Hit, Origin + FVector(0.0f, 0.0f, 300.0f), Origin - FVector(0.0f, 0.0f, 8000.0f), ECC_WorldStatic, Params))
		{
			GroundZ = (Hit.ImpactPoint.Z - Origin.Z) + 6.0f;
		}
	}
}

void ADSSignalZone::BuildAntenna()
{
	const UDSSignalScanSettings& S = Settings();
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, DSZone::CubePath);
	if (Cube == nullptr || AntennaPole == nullptr || AntennaLamp == nullptr)
	{
		return;
	}
	AntennaPole->SetStaticMesh(Cube);
	AntennaLamp->SetStaticMesh(Cube);

	// The engine cube is 1 m, so scale is meters. The antenna stands just inside the rim, on +X; a column can stand at the center.
	const bool bCentered = S.bColumnMode && S.bColumnAtCenter;
	const float Edge = bCentered ? 0.0f : FMath::Max(Radius - S.AntennaInsetMeters * DSZone::Cm, 0.0f);
	const float Height = S.AntennaHeightMeters;
	AntennaPole->SetRelativeLocation(FVector(Edge, 0.0f, GroundZ + Height * 0.5f * DSZone::Cm));
	AntennaPole->SetRelativeScale3D(FVector(S.AntennaPoleWidthMeters, S.AntennaPoleWidthMeters, Height));
	const FVector LampAt(Edge, 0.0f, GroundZ + (Height + S.AntennaLampSizeMeters * 0.5f) * DSZone::Cm);
	AntennaLamp->SetRelativeLocation(LampAt);
	AntennaLamp->SetRelativeScale3D(FVector(S.AntennaLampSizeMeters));
	// Column mode: the glowing pole is the marker, so the lamp cube goes away.
	AntennaLamp->SetVisibility(!S.bColumnMode);
	if (AntennaLight != nullptr)
	{
		const FVector LightAt = S.bColumnMode ? FVector(Edge, 0.0f, GroundZ + S.ColumnLightHeightMeters * DSZone::Cm) : LampAt;
		AntennaLight->SetRelativeLocation(LightAt);
		AntennaLight->SetAttenuationRadius(S.AntennaLightRadiusMeters * DSZone::Cm);
	}

	if (LampMaterial == nullptr)
	{
		if (UMaterialInterface* Base = DSLook::LoadEmissiveMaterial())
		{
			LampMaterial = UMaterialInstanceDynamic::Create(Base, this);
			AntennaLamp->SetMaterial(0, LampMaterial);
		}
	}
	if (S.bColumnMode)
	{
		if (PoleMaterial == nullptr)
		{
			if (UMaterialInterface* Base = DSLook::LoadEmissiveMaterial())
			{
				PoleMaterial = UMaterialInstanceDynamic::Create(Base, this);
			}
		}
		if (PoleMaterial != nullptr)
		{
			AntennaPole->SetMaterial(0, PoleMaterial);
		}
	}
	else if (UMaterialInterface* Concrete = DSLook::LoadLitMaterial(DSLook::ConcretePath))
	{
		AntennaPole->SetMaterial(0, Concrete);
	}
}

void ADSSignalZone::BuildBoundary()
{
	BoundarySegments.Reset();
	ShownSegments = 0;
	if (BoundaryRing == nullptr || Radius < 100.0f)
	{
		return;
	}
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, DSZone::CubePath);
	if (Cube == nullptr)
	{
		return;
	}
	BoundaryRing->ClearInstances();
	BoundaryRing->SetStaticMesh(Cube);
	if (BoundaryMaterial == nullptr)
	{
		// M_DS_Neon carries the instanced-static-mesh usage flag. The engine fallback does not and warns once.
		if (UMaterialInterface* Base = DSLook::LoadEmissiveMaterial())
		{
			BoundaryMaterial = UMaterialInstanceDynamic::Create(Base, this);
			BoundaryRing->SetMaterial(0, BoundaryMaterial);
		}
	}

	const float CircumferenceM = 2.0f * UE_PI * (Radius / DSZone::Cm);
	const int32 Count = FMath::Clamp(FMath::RoundToInt(CircumferenceM / 4.0f), 24, 96);
	const float LengthM = (CircumferenceM / static_cast<float>(Count)) * 1.08f;
	constexpr float HeightM = 0.05f;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Angle = (2.0f * UE_PI * static_cast<float>(Index)) / static_cast<float>(Count);
		const FVector Center(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, GroundZ);
		const FRotator Rotation(0.0f, FMath::RadiansToDegrees(Angle) + 90.0f, 0.0f);
		BoundarySegments.Add(FTransform(Rotation, Center, FVector(LengthM, Settings().BoundaryWidthMeters, HeightM)));
	}
	if (!bScanned && !bLocked)
	{
		ShowPreScanRing();
	}
}

void ADSSignalZone::ShowPreScanRing()
{
	if (BoundaryRing == nullptr)
	{
		return;
	}
	BoundaryRing->ClearInstances();
	ShownSegments = 0;
	const UDSSignalScanSettings& S = Settings();
	if (S.BoundaryPreScanShare <= 0.0f)
	{
		return;
	}
	const int32 Every = FMath::Max(S.BoundaryPreScanDashEvery, 1);
	for (int32 Index = 0; Index < BoundarySegments.Num(); Index += Every)
	{
		BoundaryRing->AddInstance(BoundarySegments[Index], false);
	}
}

void ADSSignalZone::BuildZoneLights()
{
	for (UPointLightComponent* Light : ZoneLights)
	{
		if (Light != nullptr)
		{
			Light->DestroyComponent();
		}
	}
	ZoneLights.Reset();

	const UDSSignalScanSettings& S = Settings();
	for (int32 Index = 0; Index < S.ZoneLightCount; ++Index)
	{
		UPointLightComponent* Light = NewObject<UPointLightComponent>(this, NAME_None, RF_Transient);
		if (Light == nullptr)
		{
			continue;
		}
		Light->SetupAttachment(Trigger);
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetCastShadows(false);
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetIntensity(0.0f);
		Light->SetLightColor(S.ZoneLightColor);
		Light->SetAttenuationRadius(S.ZoneLightRadiusMeters * DSZone::Cm);
		// Spread around the zone, starting opposite the antenna, a little inside the rim.
		const float Angle = UE_PI + (2.0f * UE_PI * static_cast<float>(Index)) / static_cast<float>(S.ZoneLightCount);
		const float Ring = Radius * 0.8f;
		Light->SetRelativeLocation(FVector(FMath::Cos(Angle) * Ring, FMath::Sin(Angle) * Ring, GroundZ + S.ZoneLightHeightMeters * DSZone::Cm));
		Light->SetVisibility(false);
		Light->RegisterComponent();
		ZoneLights.Add(Light);
	}
}

void ADSSignalZone::UpdateAntenna(float DeltaSeconds)
{
	const UDSSignalScanSettings& S = Settings();
	const FLinearColor Color = ZoneColor();
	float Glow = 1.0f;
	if (!bLocked)
	{
		// Unlocked: a short blink. Locked: steady in the locked color.
		BlinkClock = FMath::Fmod(BlinkClock + DeltaSeconds, FMath::Max(S.BlinkPeriodSeconds, 0.1f));
		const bool bOn = BlinkClock < S.BlinkPeriodSeconds * S.BlinkOnFraction;
		Glow = bOn ? 1.0f : S.AntennaLampOffShare;
	}
	if (LampMaterial != nullptr)
	{
		LampMaterial->SetVectorParameterValue(DSZone::ColorParam, Color * (S.AntennaLampEmissive * Glow));
	}
	if (PoleMaterial != nullptr && S.bColumnMode)
	{
		PoleMaterial->SetVectorParameterValue(DSZone::ColorParam, Color * (S.ColumnEmissive * Glow));
	}
	// A locked column can switch off entirely; the blue ground ring marks the spot instead.
	const bool bMarkerOff = bLocked && S.bColumnMode && S.bHideColumnWhenLocked;
	if (AntennaPole != nullptr)
	{
		AntennaPole->SetVisibility(!bMarkerOff);
	}
	if (AntennaLight != nullptr)
	{
		const float Intensity = bMarkerOff ? 0.0f : S.AntennaLightCandelas * (Glow >= 1.0f ? 1.0f : 0.0f);
		AntennaLight->SetLightColor(Color);
		AntennaLight->SetIntensity(Intensity);
		AntennaLight->SetVisibility(Intensity > KINDA_SMALL_NUMBER);
	}
}

void ADSSignalZone::UpdateReveal(float DeltaSeconds)
{
	if (!bScanned)
	{
		return;
	}
	const UDSSignalScanSettings& S = Settings();
	if (RevealAlpha < 1.0f)
	{
		RevealAlpha = FMath::Min(1.0f, RevealAlpha + DeltaSeconds / FMath::Max(S.RevealSeconds, 0.1f));
	}

	// The boundary sweeps in segment by segment over the first 70% of the reveal.
	const int32 Wanted = FMath::Clamp(FMath::CeilToInt(BoundarySegments.Num() * FMath::Min(RevealAlpha / 0.7f, 1.0f)), 0, BoundarySegments.Num());
	if (BoundaryRing != nullptr)
	{
		while (ShownSegments < Wanted)
		{
			BoundaryRing->AddInstance(BoundarySegments[ShownSegments], false);
			++ShownSegments;
		}
	}
	ApplyRevealLook();

	// Zone lights: off when the camera is far, otherwise each fades in during its own slice of the reveal.
	FVector View = GetActorLocation();
	if (const APlayerController* Controller = GetWorld()->GetFirstPlayerController())
	{
		if (Controller->PlayerCameraManager != nullptr)
		{
			View = Controller->PlayerCameraManager->GetCameraLocation();
		}
	}
	const bool bNear = FVector::Dist(View, GetActorLocation()) < S.ZoneLightCullMeters * DSZone::Cm + Radius;
	const int32 Count = ZoneLights.Num();
	for (int32 Index = 0; Index < Count; ++Index)
	{
		UPointLightComponent* Light = ZoneLights[Index];
		if (Light == nullptr)
		{
			continue;
		}
		const float Start = 0.2f + 0.6f * static_cast<float>(Index) / static_cast<float>(FMath::Max(Count, 1));
		const float Level = DSZone::Smooth((RevealAlpha - Start) / 0.25f);
		const float Intensity = bNear ? S.ZoneLightCandelas * Level : 0.0f;
		Light->SetIntensity(Intensity);
		Light->SetVisibility(Intensity > KINDA_SMALL_NUMBER);
	}
}

void ADSSignalZone::ApplyRevealLook()
{
	const UDSSignalScanSettings& S = Settings();
	const bool bPreScan = !bScanned && !bLocked;
	if (BoundaryMaterial != nullptr)
	{
		const float Glow = bPreScan ? S.BoundaryPreScanShare : DSZone::Smooth(RevealAlpha);
		BoundaryMaterial->SetVectorParameterValue(DSZone::ColorParam, ZoneColor() * (S.BoundaryEmissive * Glow));
	}
	if (BoundaryRing != nullptr)
	{
		const bool bVisible = bPreScan ? BoundaryRing->GetInstanceCount() > 0 : (bScanned && ShownSegments > 0);
		BoundaryRing->SetVisibility(bVisible);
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
		TEXT("DS v12 SIGNAL %s need %s clarity %d%% scanned %d"),
		*SignalData->DisplayName.ToString(),
		BandName,
		FMath::RoundToInt(Clarity * 100.0f),
		bScanned ? 1 : 0);
	GEngine->AddOnScreenDebugMessage(0xD51F9, 0.0f, FColor::Green, Message);
}

void ADSSignalZone::SetLockedState(bool bNowLocked)
{
	bLocked = bNowLocked;
	Clarity = bNowLocked ? 1.0f : 0.0f;
	if (bNowLocked)
	{
		// A locked zone stays lit: show the whole boundary at once.
		bScanned = true;
		RevealAlpha = 1.0f;
		if (BoundaryRing != nullptr)
		{
			while (ShownSegments < BoundarySegments.Num())
			{
				BoundaryRing->AddInstance(BoundarySegments[ShownSegments], false);
				++ShownSegments;
			}
		}
	}
	else
	{
		Silence();
		if (FragmentAudio != nullptr && FragmentAudio->IsPlaying())
		{
			FragmentAudio->Stop();
		}
		bScanned = false;
		RevealAlpha = 0.0f;
		ShowPreScanRing();
		for (UPointLightComponent* Light : ZoneLights)
		{
			if (Light != nullptr)
			{
				Light->SetIntensity(0.0f);
				Light->SetVisibility(false);
			}
		}
	}
	ApplyRevealLook();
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
	PlayLockFragment();
	ApplyRevealLook();
	OnSignalLocked.Broadcast(GetSignalId());
	if (UDSSignalSubsystem* Signals = GetWorld()->GetSubsystem<UDSSignalSubsystem>())
	{
		Signals->NotifyLocked(GetSignalId());
	}
}
