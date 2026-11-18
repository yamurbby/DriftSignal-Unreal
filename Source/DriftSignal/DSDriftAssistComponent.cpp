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
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UDSDriftAssistComponent::BeginPlay()
{
	Super::BeginPlay();
	if (AActor* Owner = GetOwner())
	{
		PrimaryComponentTick.AddPrerequisite(Owner, Owner->PrimaryActorTick);
	}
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

	UChaosWheeledVehicleMovementComponent* Movement = Vehicle->GetChaosVehicleMovement().Get();
	if (Movement == nullptr)
	{
		return;
	}

	const float Steering = Movement->GetSteeringInput();
	const float YawRate = FVector::DotProduct(Mesh->GetPhysicsAngularVelocityInRadians(), Vehicle->GetActorUpVector());
	UpdateHandbrakeWindow(Movement, Drift, Tuning, Drift->SpeedKmh, Steering, YawRate, DeltaTime);
	UpdateRearGrip(Movement, Drift, Tuning, bInitiationWindow, DeltaTime);

	const bool bSustaining = Drift->bIsDrifting && !Drift->bIsSpinning && !bExitLatched && bSustainHeld;
	float YawAcceleration = UpdateAngleController(Drift, Tuning, Steering, bSustaining, DeltaTime);
	if (bInitiationWindow && !FMath::IsNearlyZero(Tuning->HandbrakeYawKick) && !FMath::IsNearlyZero(HandbrakeKickSign))
	{
		YawAcceleration += HandbrakeKickSign * Tuning->HandbrakeYawKick;
	}

	ApplySpeedRetention(Vehicle, Drift, Tuning, Mesh, DeltaTime);

	const float MaxAcceleration = FMath::Max(0.0f, Tuning->DriftAssistMaxYawAcceleration);
	const float YawLimit = FMath::Max(MaxAcceleration, FMath::Abs(Tuning->HandbrakeYawKick));
	YawAcceleration = FMath::Clamp(YawAcceleration, -YawLimit, YawLimit);
	LastYawAcceleration = YawAcceleration;

	if (!FMath::IsNearlyZero(YawAcceleration))
	{
		Mesh->AddTorqueInRadians(Vehicle->GetActorUpVector() * YawAcceleration, NAME_None, true);
	}
}

void UDSDriftAssistComponent::UpdateHandbrakeWindow(UChaosWheeledVehicleMovementComponent* Movement, const UDSDriftComponent* Drift, const UDSVehicleTuning* Tuning, float SpeedKmh, float Steering, float YawRate, float DeltaTime)
{
	const bool bPressed = Movement->GetHandbrakeInput();

	if (!bPressed)
	{
		HandbrakeWindowRemaining = 0.0f;
		bHandbrakeStartPending = true;
		bYawKickSampled = false;
		HandbrakeKickSign = 0.0f;
	}
	else if (bHandbrakeStartPending && SpeedKmh >= Tuning->HandbrakeDriftMinSpeedKmh)
	{
		const bool bSteer = !FMath::IsNearlyZero(Steering);
		if (bSteer)
		{
			HandbrakeKickSign = FMath::Sign(Steering);
			HandbrakeWindowRemaining = Tuning->HandbrakeDriftWindowSeconds;
			bHandbrakeStartPending = false;
		}
		else if (!bYawKickSampled)
		{
			bYawKickSampled = true;
			if (FMath::Abs(YawRate) >= Tuning->HandbrakeYawKickDeadzone)
			{
				HandbrakeKickSign = FMath::Sign(YawRate);
				HandbrakeWindowRemaining = Tuning->HandbrakeDriftWindowSeconds;
				bHandbrakeStartPending = false;
			}
		}
	}

	bInitiationWindow = HandbrakeWindowRemaining > 0.0f;
	if (bInitiationWindow)
	{
		HandbrakeWindowRemaining = FMath::Max(0.0f, HandbrakeWindowRemaining - DeltaTime);
	}

	const bool bDrifting = Drift->bIsDrifting && !Drift->bIsSpinning;
	const bool bSuppressTorque = bPressed && bDrifting;
	if (bSuppressTorque || bHandbrakeTorqueSuppressed)
	{
		const float Strength = bSuppressTorque ? 0.0f : FMath::Clamp(Tuning->HandbrakeStrength, 0.0f, 1.0f);
		for (int32 WheelIndex = 0; WheelIndex < Movement->Wheels.Num(); ++WheelIndex)
		{
			const UChaosVehicleWheel* Wheel = Movement->Wheels[WheelIndex];
			if (Wheel == nullptr || !Wheel->bAffectedByHandbrake)
			{
				continue;
			}

			Movement->SetWheelHandbrakeTorque(WheelIndex, Wheel->MaxHandBrakeTorque * Strength);
		}
		bHandbrakeTorqueSuppressed = bSuppressTorque;
	}
}

void UDSDriftAssistComponent::UpdateRearGrip(UChaosWheeledVehicleMovementComponent* Movement, const UDSDriftComponent* Drift, const UDSVehicleTuning* Tuning, bool bHandbrakeWindow, float DeltaTime)
{
	const float Throttle = FMath::Clamp(Movement->GetThrottleInput(), 0.0f, 1.0f);
	const float Steering = Movement->GetSteeringInput();
	const bool bHandbrake = Movement->GetHandbrakeInput();
	const bool bDrifting = Drift->bIsDrifting && !Drift->bIsSpinning;
	const bool bCounter = IsCounterSteer(Steering, Drift->SlipAngleDegrees, Tuning->SteerNeutralThreshold);
	const bool bBelowExitSpeed = Drift->SpeedKmh < Tuning->DriftExitSpeedKmh;
	const bool bHolding = Throttle > Tuning->DriftSustainThrottle || bHandbrake;

	if (!bDrifting)
	{
		bExitLatched = false;
		bSustainHeld = false;
		ThrottleReleaseTime = 0.0f;
		CounterSteerTime = 0.0f;
	}
	else if (!bExitLatched)
	{
		if (bHolding)
		{
			bSustainHeld = true;
			ThrottleReleaseTime = 0.0f;
		}
		else if (bSustainHeld)
		{
			ThrottleReleaseTime += DeltaTime;
		}

		if (bCounter)
		{
			CounterSteerTime += DeltaTime;
		}
		else
		{
			CounterSteerTime = 0.0f;
		}

		if (bBelowExitSpeed
			|| (bSustainHeld && ThrottleReleaseTime >= Tuning->InputReleaseExitSeconds)
			|| CounterSteerTime >= Tuning->CounterSteerExitSeconds)
		{
			bExitLatched = true;
			bSustainHeld = false;
		}
	}

	const bool bSustain = bDrifting && bSustainHeld && !bExitLatched;
	if (bHandbrakeWindow)
	{
		AppliedRearGripScale = FMath::Clamp(Tuning->HandbrakeRearGripMultiplier, 0.0f, 1.0f);
	}
	else if (bSustain)
	{
		AppliedRearGripScale = FMath::Clamp(Tuning->DriftRearGripMultiplier, 0.0f, 1.0f);
	}
	else
	{
		const float Span = FMath::Max(1.0f - Tuning->DriftRearGripMultiplier, 0.05f);
		const float RecoverRate = Span / FMath::Max(Tuning->ExitRecoverySeconds, 0.05f);
		AppliedRearGripScale = FMath::FInterpConstantTo(AppliedRearGripScale, 1.0f, DeltaTime, RecoverRate);
	}

	WriteRearGrip(Movement, AppliedRearGripScale);
}

void UDSDriftAssistComponent::WriteRearGrip(UChaosWheeledVehicleMovementComponent* Movement, float GripScale)
{
	const bool bOverride = GripScale < 0.999f;
	if (!bOverride && !bHandbrakeGripOverridden)
	{
		return;
	}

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

bool UDSDriftAssistComponent::IsCounterSteer(float Steering, float SlipDegrees, float NeutralThreshold)
{
	return FMath::Abs(Steering) >= NeutralThreshold && Steering * SlipDegrees > 0.0f;
}

float UDSDriftAssistComponent::UpdateAngleController(const UDSDriftComponent* Drift, const UDSVehicleTuning* Tuning, float Steering, bool bSustaining, float DeltaTime)
{
	const float Slip = Drift->SlipAngleDegrees;
	float DesiredAbs = 0.0f;
	if (bSustaining)
	{
		DesiredAbs = Tuning->MidTargetDegrees;
		if (FMath::Abs(Steering) >= Tuning->SteerNeutralThreshold && !FMath::IsNearlyZero(Slip))
		{
			DesiredAbs = IsCounterSteer(Steering, Slip, Tuning->SteerNeutralThreshold)
				? Tuning->ShallowTargetDegrees
				: Tuning->DeepTargetDegrees;
		}
	}

	if (DeltaTime > KINDA_SMALL_NUMBER)
	{
		SmoothedAbsTargetDegrees = FMath::FInterpConstantTo(SmoothedAbsTargetDegrees, DesiredAbs, DeltaTime, FMath::Max(Tuning->TargetBlendSpeed, 0.0f));
	}
	const float SlideSign = Slip >= 0.0f ? 1.0f : -1.0f;
	SmoothedTargetDegrees = SlideSign * SmoothedAbsTargetDegrees;

	const float AbsoluteSlip = FMath::Abs(Slip);
	const float MaxAcceleration = FMath::Max(0.0f, Tuning->DriftAssistMaxYawAcceleration);
	if (AbsoluteSlip > Tuning->DriftSpinCorrectionDegrees && MaxAcceleration > 0.0f)
	{
		PreviousSlipDegrees = Slip;
		return FMath::Sign(Slip) * MaxAcceleration;
	}

	if (!bSustaining && !bExitLatched)
	{
		PreviousSlipDegrees = Slip;
		return 0.0f;
	}

	const float Strength = FMath::Clamp(Tuning->DriftAssistStrength, 0.0f, 1.0f);
	const float Error = Slip - SmoothedTargetDegrees;
	const float SlipRate = DeltaTime > KINDA_SMALL_NUMBER ? (Slip - PreviousSlipDegrees) / DeltaTime : 0.0f;
	PreviousSlipDegrees = Slip;
	return (Tuning->DriftAngleProportional * Error + Tuning->DriftAngleDerivative * SlipRate) * Strength;
}

void UDSDriftAssistComponent::ApplySpeedRetention(ADSVehiclePawn* Vehicle, const UDSDriftComponent* Drift, const UDSVehicleTuning* Tuning, USkeletalMeshComponent* Mesh, float DeltaTime)
{
	const float SpeedKmh = Drift->SpeedKmh;
	if (!Drift->bIsDrifting || Drift->bIsSpinning || DeltaTime <= KINDA_SMALL_NUMBER)
	{
		RetentionSpeedKmh = SpeedKmh;
		return;
	}

	UChaosWheeledVehicleMovementComponent* Movement = Vehicle->GetChaosVehicleMovement().Get();
	const float Throttle = Movement != nullptr ? FMath::Clamp(Movement->GetThrottleInput(), 0.0f, 1.0f) : 0.0f;
	const float Handbrake = (Movement != nullptr && Movement->GetHandbrakeInput()) ? 1.0f : 0.0f;
	const float Strength = FMath::Clamp(Tuning->DriftAssistStrength, 0.0f, 1.0f);
	const float Scale = FMath::Min(FMath::Max(Throttle, Handbrake) * Strength * FMath::Max(Tuning->DriftSpeedRetention, 0.0f), 1.0f);
	const float LostKmh = RetentionSpeedKmh - SpeedKmh;
	if (Scale <= 0.0f || LostKmh <= 0.0f)
	{
		RetentionSpeedKmh = SpeedKmh;
		return;
	}

	FVector Velocity = Mesh->GetPhysicsLinearVelocity();
	Velocity.Z = 0.0f;
	if (Velocity.IsNearlyZero())
	{
		RetentionSpeedKmh = SpeedKmh;
		return;
	}

	constexpr float CmPerSecPerKmh = 100000.0f / 3600.0f;
	const float RestoredKmh = LostKmh * Scale;
	const float Acceleration = (RestoredKmh / DeltaTime) * CmPerSecPerKmh;
	Mesh->AddForce(Velocity.GetSafeNormal() * Acceleration, NAME_None, true);
	RetentionSpeedKmh = SpeedKmh + RestoredKmh;
}
