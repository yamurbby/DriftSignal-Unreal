// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSTitleStage.h"
#include "DSGrayboxBuilder.h"
#include "DSProceduralRadio.h"
#include "DSSignalScanSettings.h"
#include "DSSignalZone.h"
#include "Camera/CameraComponent.h"
#include "Components/ArrowComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

ADSTitleStage::ADSTitleStage()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(RootComponent);
	Camera->SetFieldOfView(60.0f);

	CarSpot = CreateDefaultSubobject<UArrowComponent>(TEXT("CarSpot"));
	CarSpot->SetupAttachment(RootComponent);
	CarSpot->ArrowSize = 4.0f;
	CarSpot->SetRelativeLocation(FVector(1200.0f, 300.0f, 0.0f));

	ColumnSpot = CreateDefaultSubobject<USceneComponent>(TEXT("ColumnSpot"));
	ColumnSpot->SetupAttachment(RootComponent);
	ColumnSpot->SetRelativeLocation(FVector(2200.0f, -400.0f, 0.0f));

	StaticAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("StaticAudio"));
	StaticAudio->SetupAttachment(RootComponent);
	StaticAudio->bAutoActivate = false;
	StaticAudio->bAllowSpatialization = false;
}

void ADSTitleStage::BeginPlay()
{
	Super::BeginPlay();
	CameraHome = Camera->GetRelativeTransform();
	Radio = NewObject<UDSProceduralRadio>(this);
	SpawnColumn();
	// The controller may have opened the title before this BeginPlay ran; start the static now.
	if (bActive)
	{
		SetTitleActive(true);
	}
}

void ADSTitleStage::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Radio != nullptr)
	{
		Radio->Stop();
	}
	Super::EndPlay(EndPlayReason);
}

void ADSTitleStage::SpawnColumn()
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}

	// Same look as the real signals: the builder's scan settings (DA_SignalScan).
	UDSSignalScanSettings* Look = nullptr;
	for (TActorIterator<ADSGrayboxBuilder> It(World); It; ++It)
	{
		Look = It->ScanSettings.IsNull() ? nullptr : It->ScanSettings.LoadSynchronous();
		break;
	}

	const FTransform Transform(FRotator::ZeroRotator, ColumnSpot->GetComponentLocation());
	Column = World->SpawnActorDeferred<ADSSignalZone>(ADSSignalZone::StaticClass(), Transform, this);
	if (Column == nullptr)
	{
		return;
	}
	Column->bDisplayOnly = true;
	Column->Radius = ColumnRingRadius;
	Column->ScanSettings = Look;
	Column->FinishSpawning(Transform);
	Column->SetActorHiddenInGame(!bActive);
}

void ADSTitleStage::SetTitleActive(bool bNowActive)
{
	bActive = bNowActive;
	SetActorTickEnabled(bNowActive);
	// The column is scenery for the title only; while driving it would read as a real signal.
	if (Column != nullptr)
	{
		Column->SetActorHiddenInGame(!bNowActive);
	}
	if (Radio == nullptr)
	{
		return;
	}
	if (bNowActive && StaticVolume > 0.0f)
	{
		Radio->Start(StaticAudio, FName(TEXT("TitleStatic")));
	}
	else
	{
		Radio->Stop();
	}
}

FTransform ADSTitleStage::GetCarTransform() const
{
	return CarSpot->GetComponentTransform();
}

void ADSTitleStage::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bActive)
	{
		return;
	}

	Clock += DeltaSeconds;
	// -0.5..0.5, smooth at both ends: a slow slide that eases back.
	const float Phase = 0.5f * FMath::Sin(Clock * PI / FMath::Max(1.0f, DriftSeconds));
	FTransform Moved = CameraHome;
	Moved.AddToTranslation(CameraHome.GetRotation().RotateVector(DriftOffset * Phase));
	Moved.ConcatenateRotation(FRotator(0.0f, DriftYawDegrees * Phase, 0.0f).Quaternion());
	Camera->SetRelativeTransform(Moved);

	if (Radio != nullptr && StaticVolume > 0.0f)
	{
		Radio->Update(DeltaSeconds, StaticClarity, StaticVolume);
	}
}
