// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSDriftAssistComponent.h"
#include "DSDriftComponent.h"
#include "DSVehiclePawn.h"
#include "DSVehicleTuning.h"
#include "ChaosVehicleWheel.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"

UDSDriftAssistComponent::UDSDriftAssistComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// Before physics, using the drift state from the previous post-physics tick.
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UDSDriftAssistComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	LastYawAcceleration = 0.0f;

	ADSVehiclePawn* Vehicle = Cast<ADSVehiclePawn>(GetOwner());
	const UDSDriftComponent* Drift = Vehicle != nullptr ? Vehicle->Drift.Get() : nullptr;
	const UDSVehicleTuning* Tuning = Vehicle != nullptr ? Vehicle->Tuning.Get() : nullptr;
	USkeletalMeshComponent* Mesh = Vehicle != nullptr ? Vehicle->GetMesh() : nullptr;
	if (Vehicle == nullptr || Drift == nullptr || Tuning == nullptr || Mesh == nullptr || !Mesh->IsSimulatingPhysics())
	{
		return;
	}

	float YawAcceleration = ApplyHandbrakeInitiation(Vehicle, Tuning, DeltaTime);

	if (Drift->bIsDrifting && !Drift->bIsSpinning && Tuning->DriftAssistStrength > 0.0f)
	{
		const FVector Up = Vehicle->GetActorUpVector();
		const float YawRate = FVector::DotProduct(Mesh->GetPhysicsAngularVelocityInRadians(), Up);
		const float AbsoluteSlip = FMath::Abs(Drift->SlipAngleDegrees);
		const float Excess = AbsoluteSlip - Tuning->DriftAssistTargetAngleDegrees;
		if (Excess > 0.0f)
		{
			const float FullEffect = FMath::Max(Tuning->DriftAssistFullEffectDegrees, 1.0f);
			const float ExcessAlpha = FMath::Clamp(Excess / FullEffect, 0.0f, 1.0f);
			const float Strength = FMath::Clamp(Tuning->DriftAssistStrength, 0.0f, 1.0f);

			YawAcceleration += -YawRate * Tuning->DriftAssistYawDamping * Strength * ExcessAlpha;
			YawAcceleration += FMath::Sign(Drift->SlipAngleDegrees) * Excess * Tuning->DriftAssistCounterSteer * Strength;
		}
	}

	const float MaxAcceleration = FMath::Max(0.0f, Tuning->DriftAssistMaxYawAcceleration);
	const float KickLimit = FMath::Max(MaxAcceleration, FMath::Abs(Tuning->HandbrakeYawKick));
	YawAcceleration = FMath::Clamp(YawAcceleration, -KickLimit, KickLimit);
	LastYawAcceleration = YawAcceleration;

	if (!FMath::IsNearlyZero(YawAcceleration))
	{
		Mesh->AddTorqueInRadians(Vehicle->GetActorUpVector() * YawAcceleration, NAME_None, true);
	}
}

float UDSDriftAssistComponent::ApplyHandbrakeInitiation(ADSVehiclePawn* Vehicle, const UDSVehicleTuning* Tuning, float DeltaTime)
{
	UChaosWheeledVehicleMovementComponent* Movement = Vehicle->GetChaosVehicleMovement().Get();
	if (Movement == nullptr)
	{
		return 0.0f;
	}

	const UDSDriftComponent* Drift = Vehicle->Drift.Get();
	const float SpeedKmh = Drift != nullptr ? Drift->SpeedKmh : 0.0f;
	const bool bHold = Movement->GetHandbrakeInput() && SpeedKmh > Tuning->HandbrakeDriftMinSpeedKmh;
	const float RecoveryRate = 1.0f / FMath::Max(Tuning->HandbrakeGripRecoverySeconds, 0.05f);
	if (bHold)
	{
		HandbrakeGripAlpha = 0.0f;
	}
	else
	{
		HandbrakeGripAlpha = FMath::FInterpConstantTo(HandbrakeGripAlpha, 1.0f, DeltaTime, RecoveryRate);
	}

	const float GripScale = FMath::Lerp(FMath::Clamp(Tuning->HandbrakeRearGripMultiplier, 0.0f, 1.0f), 1.0f, HandbrakeGripAlpha);
	const bool bOverride = GripScale < 0.999f;
	if (bOverride || bHandbrakeGripOverridden)
	{
		for (int32 WheelIndex = 0; WheelIndex < Movement->Wheels.Num(); ++WheelIndex)
		{
			const UChaosVehicleWheel* Wheel = Movement->Wheels[WheelIndex];
			if (Wheel == nullptr || Wheel->AxleType != EAxleType::Rear)
			{
				continue;
			}

			Movement->SetWheelFrictionMultiplier(WheelIndex, Wheel->FrictionForceMultiplier * GripScale);
			Movement->SetWheelSlipGraphMultiplier(WheelIndex, GripScale);
		}
		bHandbrakeGripOverridden = bOverride;
	}

	if (!bHold || FMath::IsNearlyZero(Tuning->HandbrakeYawKick))
	{
		return 0.0f;
	}

	return Movement->GetSteeringInput() * Tuning->HandbrakeYawKick;
}
