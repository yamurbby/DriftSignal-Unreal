// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSVehiclePawn.h"
#include "DSVehicleTuning.h"
#include "DSDriftComponent.h"
#include "DSDriftAssistComponent.h"
#include "DSRecoveryComponent.h"
#include "DSSkidMarkComponent.h"
#include "DSTireSmokeComponent.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "ChaosVehicleWheel.h"
#include "DriftSignal.h"
#include "Components/PointLightComponent.h"
#include "Components/RectLightComponent.h"
#include "GameFramework/SpringArmComponent.h"

ADSVehiclePawn::ADSVehiclePawn()
{
	Drift = CreateDefaultSubobject<UDSDriftComponent>(TEXT("Drift"));
	DriftAssist = CreateDefaultSubobject<UDSDriftAssistComponent>(TEXT("DriftAssist"));
	Recovery = CreateDefaultSubobject<UDSRecoveryComponent>(TEXT("Recovery"));
	SkidMarks = CreateDefaultSubobject<UDSSkidMarkComponent>(TEXT("SkidMarks"));
	TireSmoke = CreateDefaultSubobject<UDSTireSmokeComponent>(TEXT("TireSmoke"));

	CarFillLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("CarFillLight"));
	if (USpringArmComponent* Arm = GetBackSpringArm())
	{
		CarFillLight->SetupAttachment(Arm, USpringArmComponent::SocketName);
	}
	CarFillLight->SetMobility(EComponentMobility::Movable);
	CarFillLight->SetCastShadows(false);
	CarFillLight->SetIntensity(0.0f);
	CarFillLight->SetLightingChannels(false, true, false);

	// Rect lights emit along +X; pitched -90 they face down, with SourceHeight along the car and SourceWidth across it.
	UnderglowLight = CreateDefaultSubobject<URectLightComponent>(TEXT("UnderglowLight"));
	UnderglowLight->SetupAttachment(GetMesh());
	UnderglowLight->SetRelativeLocation(FVector(0.0f, 0.0f, 20.0f));
	UnderglowLight->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));
	UnderglowLight->SetMobility(EComponentMobility::Movable);
	UnderglowLight->SetCastShadows(false);
	UnderglowLight->SetLightColor(FLinearColor(0.08f, 0.35f, 1.0f));
	UnderglowLight->SetIntensity(40.0f);
	UnderglowLight->SetAttenuationRadius(350.0f);
	UnderglowLight->SetSourceWidth(170.0f);
	UnderglowLight->SetSourceHeight(380.0f);
}

void ADSVehiclePawn::DoResetVehicle()
{
	if (Recovery != nullptr)
	{
		Recovery->RespawnNow(TEXT("respawn key"));
	}
}

void ADSVehiclePawn::BeginPlay()
{
	Super::BeginPlay();

	if (Tuning == nullptr)
	{
		UE_LOG(LogDriftSignal, Warning, TEXT("%s has no UDSVehicleTuning. Steering keeps the Chaos movement component rates."), *GetName());
	}

	ApplyTuning();
}

void ADSVehiclePawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ApplyTuning();
}

void ADSVehiclePawn::ApplyTuning()
{
	if (Tuning == nullptr)
	{
		return;
	}

	UChaosWheeledVehicleMovementComponent* Movement = GetChaosVehicleMovement().Get();
	if (Movement == nullptr)
	{
		return;
	}

	// Chaos already ramps RawSteeringInput in PreTickGT. These rates are that ramp.
	Movement->SteeringInputRate.RiseRate = Tuning->SteeringRampUpSpeed;
	Movement->SteeringInputRate.FallRate = Tuning->SteeringRampDownSpeed;
	Movement->HandbrakeInputRate.RiseRate = Tuning->HandbrakeRampUpSpeed;
	Movement->HandbrakeInputRate.FallRate = Tuning->HandbrakeRampDownSpeed;

	if (Movement->Wheels.Num() == 0)
	{
		return;
	}

	const float Strength = FMath::Clamp(Tuning->HandbrakeStrength, 0.0f, 1.0f);
	if (FMath::IsNearlyEqual(AppliedHandbrakeStrength, Strength))
	{
		return;
	}

	for (int32 WheelIndex = 0; WheelIndex < Movement->Wheels.Num(); ++WheelIndex)
	{
		const UChaosVehicleWheel* Wheel = Movement->Wheels[WheelIndex];
		if (Wheel == nullptr || !Wheel->bAffectedByHandbrake)
		{
			continue;
		}

		Movement->SetWheelHandbrakeTorque(WheelIndex, Wheel->MaxHandBrakeTorque * Strength);
	}

	AppliedHandbrakeStrength = Strength;
}
