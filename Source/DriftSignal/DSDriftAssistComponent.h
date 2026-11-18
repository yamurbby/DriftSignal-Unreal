// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DSDriftAssistComponent.generated.h"

class UDSDriftComponent;
class UDSVehicleTuning;
class ADSVehiclePawn;
class USkeletalMeshComponent;
class UChaosWheeledVehicleMovementComponent;

/**
 * Holds a drift at an angle chosen by the keyboard: steer into the slide, hold the wheel, or counter-steer.
 * Rear grip stays reduced while the throttle sustains the drift. Releasing the throttle, or holding
 * counter-steer, restores grip and lets the nose straighten. A large slip gets a full yaw correction.
 */
UCLASS(ClassGroup=(DriftSignal), meta=(BlueprintSpawnableComponent))
class UDSDriftAssistComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UDSDriftAssistComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Yaw acceleration applied this frame, radians per second squared. Zero when the controller is idle. */
	float GetLastYawAcceleration() const { return LastYawAcceleration; }

	/** Signed slip the controller is steering toward, degrees. Zero when it is not holding an angle. */
	float GetTargetAngleDegrees() const { return SmoothedTargetDegrees; }

private:

	float LastYawAcceleration = 0.0f;
	float SmoothedTargetDegrees = 0.0f;
	float SmoothedAbsTargetDegrees = 0.0f;
	float PreviousSlipDegrees = 0.0f;

	/** Rear friction scale currently written to the wheels. 1 is the wheel asset's friction. */
	float AppliedRearGripScale = 1.0f;

	float HandbrakeWindowRemaining = 0.0f;
	float RetentionSpeedKmh = 0.0f;
	float ThrottleReleaseTime = 0.0f;
	float CounterSteerTime = 0.0f;

	bool bHandbrakeStartPending = true;
	bool bYawKickSampled = false;
	float HandbrakeKickSign = 0.0f;
	bool bHandbrakeGripOverridden = false;
	bool bHandbrakeTorqueSuppressed = false;
	bool bExitLatched = false;
	bool bSustainHeld = false;
	bool bInitiationWindow = false;

	void UpdateHandbrakeWindow(UChaosWheeledVehicleMovementComponent* Movement, const UDSDriftComponent* Drift, const UDSVehicleTuning* Tuning, float SpeedKmh, float Steering, float YawRate, float DeltaTime);
	void UpdateRearGrip(UChaosWheeledVehicleMovementComponent* Movement, const UDSDriftComponent* Drift, const UDSVehicleTuning* Tuning, bool bHandbrakeWindow, float DeltaTime);
	float UpdateAngleController(const UDSDriftComponent* Drift, const UDSVehicleTuning* Tuning, float Steering, bool bSustaining, float DeltaTime);
	void ApplySpeedRetention(ADSVehiclePawn* Vehicle, const UDSDriftComponent* Drift, const UDSVehicleTuning* Tuning, USkeletalMeshComponent* Mesh, float DeltaTime);
	void WriteRearGrip(UChaosWheeledVehicleMovementComponent* Movement, float GripScale);
	static bool IsCounterSteer(float Steering, float SlipDegrees, float NeutralThreshold);
};
