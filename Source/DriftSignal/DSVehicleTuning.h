// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DSVehicleTuning.generated.h"

/**
 * One drift-angle band, in degrees of slip angle.
 * Placeholder ranges. Drift detection does not read these yet.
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
 * - Drift assist 0.35. Not applied until the assist component exists.
 * - Bands: SHALLOW 8–22, MID 22–40, DEEP 40–65. Not applied until drift detection exists.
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

	/** Reserved for UDSDriftAssistComponent. Not read yet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift", meta=(ClampMin="0.0", ClampMax="1.0", UIMin="0.0", UIMax="1.0"))
	float DriftAssistStrength = 0.35f;

	/** Reserved for drift detection. Not read yet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift")
	FDSDriftAngleBand ShallowBand;

	/** Reserved for drift detection. Not read yet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift")
	FDSDriftAngleBand MidBand;

	/** Reserved for drift detection. Not read yet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift")
	FDSDriftAngleBand DeepBand;

	UDSVehicleTuning();
};
