// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DSVehicleTuning.generated.h"

/**
 * One drift-angle band, in degrees of absolute slip angle.
 * Placeholder ranges. UDSDriftComponent reads these.
 */
USTRUCT(BlueprintType)
struct FDSDriftAngleBand
{
	GENERATED_BODY()

public:

	/** Inclusive lower bound, degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Band", meta=(ClampMin="0.0", ClampMax="180.0", Units="deg"))
	float MinAngleDegrees = 0.0f;

	/** Inclusive upper bound, degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Band", meta=(ClampMin="0.0", ClampMax="180.0", Units="deg"))
	float MaxAngleDegrees = 0.0f;
};

/**
 * Driving numbers for one car. Edit the asset; do not bury these in C++.
 *
 * Placeholder defaults (2026-11-17), not playtested:
 * - Steering ramp 2.0 up / 3.5 down. Chaos's own default rate is 5, so this is slower on purpose.
 * - Handbrake ramp 8 / 8 and strength 1, so the handbrake still matches the wheel asset.
 * - Drift assist 0.35. While drifting and past the target angle, yaw damping and counter-steer torque pull the nose back. They do not create extra slip, so the car can still straighten.
 * - Drift enter 30 km/h and 12 deg, exit 22 km/h and 8 deg. Exit is the lower pair so the flag does not flicker.
 * - Band hysteresis 2 deg. Bands: SHALLOW 8–22, MID 22–40, DEEP 40–65. A shared edge belongs to the deeper band.
 * - Spin angle 90 deg. Above that the readout says SPIN and the band stays None. Reverse and nose-backward motion are never a drift.
 *
 * Steering and handbrake rates are input units per second. Full steer or full handbrake is 1.
 */
UCLASS(BlueprintType)
class UDSVehicleTuning : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:

	/** How fast steering moves away from center, in input units per second. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Steering", meta=(ClampMin="0.01", UIMin="0.01"))
	float SteeringRampUpSpeed = 2.0f;

	/** How fast steering returns toward center, in input units per second. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Steering", meta=(ClampMin="0.01", UIMin="0.01"))
	float SteeringRampDownSpeed = 3.5f;

	/** How fast the handbrake reaches full lock, in input units per second. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Handbrake", meta=(ClampMin="0.01", UIMin="0.01"))
	float HandbrakeRampUpSpeed = 8.0f;

	/** How fast the handbrake releases, in input units per second. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Handbrake", meta=(ClampMin="0.01", UIMin="0.01"))
	float HandbrakeRampDownSpeed = 8.0f;

	/**
	 * Scales each handbrake wheel's MaxHandBrakeTorque. 1 keeps the wheel asset's torque.
	 * 0 disables handbrake torque.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Handbrake", meta=(ClampMin="0.0", ClampMax="1.0", UIMin="0.0", UIMax="1.0"))
	float HandbrakeStrength = 1.0f;

	/**
	 * Master scale for drift assist, 0 to 1. 0 leaves the car unassisted.
	 * Placeholder 0.35.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift Assist", meta=(ClampMin="0.0", ClampMax="1.0", UIMin="0.0", UIMax="1.0"))
	float DriftAssistStrength = 0.35f;

	/**
	 * Absolute slip the assist tries to hold, degrees. Below this, assist adds nothing.
	 * Placeholder 18, near the top of the SHALLOW band. The earlier 32 was above the slides this car actually reached.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift Assist", meta=(ClampMin="0.0", ClampMax="180.0", Units="deg"))
	float DriftAssistTargetAngleDegrees = 18.0f;

	/**
	 * Extra degrees past the target at which yaw damping reaches full strength.
	 * Placeholder 25.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift Assist", meta=(ClampMin="1.0", UIMin="1.0", Units="deg"))
	float DriftAssistFullEffectDegrees = 25.0f;

	/**
	 * Yaw damping at full effect, before DriftAssistStrength.
	 * Radians per second squared, per radian per second of yaw rate. Placeholder 3.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift Assist", meta=(ClampMin="0.0", UIMin="0.0"))
	float DriftAssistYawDamping = 3.0f;

	/**
	 * Counter-steer acceleration per degree of slip past the target, before DriftAssistStrength.
	 * Radians per second squared per degree. Placeholder 0.05. Positive slip (velocity to the right of the nose) yaws the nose right.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift Assist", meta=(ClampMin="0.0", UIMin="0.0"))
	float DriftAssistCounterSteer = 0.05f;

	/** Cap on the assist yaw acceleration, radians per second squared. Placeholder 2.5. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift Assist", meta=(ClampMin="0.0", UIMin="0.0"))
	float DriftAssistMaxYawAcceleration = 2.5f;

	/** Horizontal speed that starts a drift, kilometres per hour. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift", meta=(ClampMin="0.0", UIMin="0.0"))
	float DriftEnterSpeedKmh = 30.0f;

	/** Horizontal speed that ends a drift. Keep this below the enter speed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift", meta=(ClampMin="0.0", UIMin="0.0"))
	float DriftExitSpeedKmh = 22.0f;

	/** Absolute slip angle that starts a drift, degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift", meta=(ClampMin="0.0", ClampMax="180.0", Units="deg"))
	float DriftEnterAngleDegrees = 12.0f;

	/** Absolute slip angle that ends a drift. Keep this below the enter angle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift", meta=(ClampMin="0.0", ClampMax="180.0", Units="deg"))
	float DriftExitAngleDegrees = 8.0f;

	/** Extra degrees a current band keeps before it is allowed to change. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift", meta=(ClampMin="0.0", ClampMax="45.0", Units="deg"))
	float DriftBandHysteresisDegrees = 2.0f;

	/** Below this horizontal speed, slip is forced to 0 and the state is grip. Stops a stopped car reading ±180. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift", meta=(ClampMin="0.0", UIMin="0.0"))
	float DriftLowSpeedGripKmh = 5.0f;

	/**
	 * While the handbrake is held above HandbrakeDriftMinSpeedKmh, rear-wheel friction is multiplied by this.
	 * 1 keeps the wheel asset's friction. Placeholder 0.2.
	 * Applied with SetWheelFrictionMultiplier. SetWheelSlipGraphMultiplier gets the same scale, but the
	 * sports wheels have an empty lateral slip graph, so that second call does not change their lateral force.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Handbrake", meta=(ClampMin="0.0", ClampMax="1.0", UIMin="0.0", UIMax="1.0"))
	float HandbrakeRearGripMultiplier = 0.2f;

	/** Horizontal speed required before the handbrake cuts rear grip and adds the yaw kick. Placeholder 30 km/h. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Handbrake", meta=(ClampMin="0.0", UIMin="0.0"))
	float HandbrakeDriftMinSpeedKmh = 30.0f;

	/**
	 * Yaw acceleration at full steer while the handbrake initiation is active, radians per second squared.
	 * Positive steer yaws the nose right. 0 disables the kick. Placeholder 1.5.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Handbrake", meta=(ClampMin="0.0", UIMin="0.0"))
	float HandbrakeYawKick = 1.5f;

	/** Seconds to restore rear grip after the handbrake is released. Placeholder 0.35. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Handbrake", meta=(ClampMin="0.0", UIMin="0.0"))
	float HandbrakeGripRecoverySeconds = 0.35f;

	/** Absolute slip above this is a spin, not a drift. Placeholder 90 degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift", meta=(ClampMin="0.0", ClampMax="180.0", Units="deg"))
	float DriftSpinAngleDegrees = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift")
	FDSDriftAngleBand ShallowBand;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift")
	FDSDriftAngleBand MidBand;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift")
	FDSDriftAngleBand DeepBand;

	UDSVehicleTuning();
};
