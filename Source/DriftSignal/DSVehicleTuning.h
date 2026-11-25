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
	 * Master scale for the drift angle controller, 0 to 1. 0 leaves the car unassisted.
	 * Placeholder 0.35.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift Assist", meta=(ClampMin="0.0", ClampMax="1.0", UIMin="0.0", UIMax="1.0"))
	float DriftAssistStrength = 0.35f;

	/**
	 * Unused by the angle controller. Kept so existing assets still load.
	 * The controller holds Deep, Mid, or Shallow instead of this single angle.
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

	/**
	 * While drifting, fraction of the speed lost since last tick that is pushed back along the velocity.
	 * Multiplied by throttle and DriftAssistStrength, then clamped to 1 so the car cannot gain speed from it.
	 * Placeholder 1.5, so a saved assist strength of 0.6 still returns about 90% of the loss at full throttle.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift Assist", meta=(ClampMin="0.0", UIMin="0.0"))
	float DriftSpeedRetention = 1.5f;

	/** Rear friction scale while a drift is sustained. 1 is the wheel asset's friction. Placeholder 0.6. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift Assist", meta=(ClampMin="0.0", ClampMax="1.0", UIMin="0.0", UIMax="1.0"))
	float DriftRearGripMultiplier = 0.6f;

	/** Throttle required to sustain a drift. Placeholder 0.5. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift Assist", meta=(ClampMin="0.0", ClampMax="1.0", UIMin="0.0", UIMax="1.0"))
	float DriftSustainThrottle = 0.5f;

	/** Absolute slip held when steering into the slide. Placeholder 50 degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift Assist", meta=(ClampMin="0.0", ClampMax="180.0", Units="deg"))
	float DeepTargetDegrees = 50.0f;

	/** Absolute slip held with no steering. Placeholder 30 degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift Assist", meta=(ClampMin="0.0", ClampMax="180.0", Units="deg"))
	float MidTargetDegrees = 30.0f;

	/** Absolute slip held while counter-steering. Placeholder 15 degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift Assist", meta=(ClampMin="0.0", ClampMax="180.0", Units="deg"))
	float ShallowTargetDegrees = 15.0f;

	/** How fast the held angle moves between targets, degrees per second. Placeholder 90. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift Assist", meta=(ClampMin="0.0", UIMin="0.0"))
	float TargetBlendSpeed = 90.0f;

	/** |steering| below this counts as no steer. Placeholder 0.2. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift Assist", meta=(ClampMin="0.0", ClampMax="1.0", UIMin="0.0", UIMax="1.0"))
	float SteerNeutralThreshold = 0.2f;

	/** Yaw acceleration per degree of slip error, before DriftAssistStrength. Radians per second squared. Placeholder 0.25. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift Assist", meta=(ClampMin="0.0", UIMin="0.0"))
	float DriftAngleProportional = 0.25f;

	/** Yaw acceleration per degree per second of slip rate, before DriftAssistStrength. Placeholder 0.02. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift Assist", meta=(ClampMin="0.0", UIMin="0.0"))
	float DriftAngleDerivative = 0.02f;

	/** Seconds both throttle and handbrake must stay released before sustain ends. Placeholder 0.4. A saved value on Throttle Release Exit Seconds is not used. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift Assist", meta=(ClampMin="0.0", UIMin="0.0"))
	float InputReleaseExitSeconds = 0.4f;

	/** Unused by the sustain exit. Kept so a saved asset still loads. The exit timer is InputReleaseExitSeconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift Assist", meta=(ClampMin="0.0", UIMin="0.0"))
	float ThrottleReleaseExitSeconds = 0.3f;

	/** Counter-steer held this long ends the sustain. Placeholder 0.6 seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift Assist", meta=(ClampMin="0.0", UIMin="0.0"))
	float CounterSteerExitSeconds = 0.6f;

	/** Seconds to restore rear grip after sustain ends. Placeholder 0.4. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift Assist", meta=(ClampMin="0.05", UIMin="0.05"))
	float ExitRecoverySeconds = 0.4f;

	/** Above this absolute slip, yaw correction uses the full Max Yaw Accel toward center. Placeholder 80 degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift Assist", meta=(ClampMin="0.0", ClampMax="180.0", Units="deg"))
	float DriftSpinCorrectionDegrees = 80.0f;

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

	/** Below this horizontal speed the state is grip. A crawl never reports SPIN. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift", meta=(ClampMin="0.0", UIMin="0.0"))
	float SpinReportMinSpeedKmh = 10.0f;

	/**
	 * For HandbrakeDriftWindowSeconds after the handbrake is pressed, above HandbrakeDriftMinSpeedKmh,
	 * rear-wheel friction is multiplied by this. 1 keeps the wheel asset's friction. Placeholder 0.2.
	 * Applied with SetWheelFrictionMultiplier. SetWheelSlipGraphMultiplier gets the same scale, but the
	 * sports wheels have an empty lateral slip graph, so that second call does not change their lateral force.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Handbrake", meta=(ClampMin="0.0", ClampMax="1.0", UIMin="0.0", UIMax="1.0"))
	float HandbrakeRearGripMultiplier = 0.2f;

	/** How long after a handbrake press the rear-grip cut and yaw kick stay active, even if the key is held. Placeholder 0.4. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Handbrake", meta=(ClampMin="0.0", UIMin="0.0"))
	float HandbrakeDriftWindowSeconds = 0.4f;

	/** Horizontal speed required before a held handbrake cuts rear grip and adds the yaw kick. Placeholder 25 km/h. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Handbrake", meta=(ClampMin="0.0", UIMin="0.0"))
	float HandbrakeDriftMinSpeedKmh = 25.0f;

	/**
	 * Below this absolute yaw rate, radians per second, a handbrake press with no steer does not kick.
	 * Placeholder 0.2.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Handbrake", meta=(ClampMin="0.0", UIMin="0.0"))
	float HandbrakeYawKickDeadzone = 0.2f;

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

	// Recovery (UDSRecoveryComponent): puts the car back on the nearest road.

	/** Respawn on its own after a flip or a fall into the sea. The respawn key works either way. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Recovery")
	bool bAutoRecover = true;

	/** The car counts as flipped while its up vector, dotted with world up, is below this. 0.3 is about 72 degrees of tilt, so a car on its side counts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Recovery", meta=(ClampMin="-1.0", ClampMax="1.0"))
	float FlipUpDot = 0.3f;

	/** Flipped only counts while the car is slower than this, so a wild roll that lands on the wheels is left alone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Recovery", meta=(ClampMin="0.0", Units="km/h"))
	float FlipMaxSpeedKmh = 15.0f;

	/** Seconds flipped and slow before the respawn. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Recovery", meta=(ClampMin="0.0", Units="s"))
	float FlipSeconds = 2.0f;

	/** World height, meters. The car's center below this means it is in the sea or off the map. The sea surface is at -1.5 m. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Recovery")
	float FallBelowZMeters = -1.2f;

	/** Seconds below FallBelowZMeters before the respawn. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Recovery", meta=(ClampMin="0.0", Units="s"))
	float FallSeconds = 0.4f;

	/** Height above the road center line where the car is put back, meters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Recovery", meta=(ClampMin="0.0"))
	float RespawnLiftMeters = 1.2f;

	/** Fade from black after a respawn, seconds. 0 skips the fade. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Recovery", meta=(ClampMin="0.0", Units="s"))
	float RespawnFadeSeconds = 0.6f;

	/** Seconds after a respawn before the automatic checks run again, so the car can settle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Recovery", meta=(ClampMin="0.0", Units="s"))
	float RespawnGraceSeconds = 1.5f;

	UDSVehicleTuning();
};
