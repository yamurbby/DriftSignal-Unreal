// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DSDriftFXSettings.generated.h"

class UMaterialInterface;

/**
 * Drift visuals on the car: skid marks (UDSSkidMarkComponent) and tire smoke (UDSTireSmokeComponent). The car loads DA_DriftFX; without it the class defaults
 * below are used.
 */
UCLASS(BlueprintType)
class UDSDriftFXSettings : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:

	// Skid marks

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Skid Marks")
	bool bSkidMarks = true;

	/** Marks are laid while UDSDriftComponent reports a drift. On: also while a rear wheel skids (hard braking, handbrake). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Skid Marks")
	bool bMarkWhenSkidding = false;

	/** No marks below this speed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Skid Marks", meta=(ClampMin="0.0", Units="km/h"))
	float MarkMinSpeedKmh = 15.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Skid Marks", meta=(ClampMin="0.02"))
	float MarkWidthMeters = 0.22f;

	/** A new strip is laid each time the wheel has moved this far. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Skid Marks", meta=(ClampMin="0.05"))
	float SegmentLengthMeters = 0.35f;

	/** Strips per rear wheel. The oldest strip is reused once the limit is reached. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Skid Marks", meta=(ClampMin="16", ClampMax="4000"))
	int32 MaxMarksPerWheel = 500;

	/** Height above the road contact point (the collision top), centimeters. The Fab surface tiles sit up to 3.4 cm above it (pads), so this must clear them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Skid Marks", meta=(ClampMin="0.0"))
	float MarkLiftCm = 5.0f;

	/** Strip thickness, centimeters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Skid Marks", meta=(ClampMin="0.1"))
	float MarkThicknessCm = 1.0f;

	/** A jump longer than this between two frames (respawn, teleport) starts a new line instead of joining them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Skid Marks", meta=(ClampMin="0.5"))
	float MaxGapMeters = 3.0f;

	/** Rubber color on the wet asphalt material (M_DS_WetAsphalt, or the engine basic material). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Skid Marks")
	FLinearColor MarkColor = FLinearColor(0.006f, 0.006f, 0.008f, 1.0f);

	/** Matte rubber on the glossy wet road, so the marks read as breaks in the reflections. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Skid Marks", meta=(ClampMin="0.0", ClampMax="1.0"))
	float MarkRoughness = 0.8f;

	// Tire smoke (UDSTireSmokeComponent)

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Smoke")
	bool bSmoke = true;

	/** Translucent puff material with "BaseColor" and "Opacity"; per-instance custom data 0 is the puff's fade. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Smoke")
	TSoftObjectPtr<UMaterialInterface> SmokeMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/DriftSignal/Materials/M_DS_Smoke.M_DS_Smoke")));

	/** Puffs alive at once, for both rear wheels together. The pool never grows. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Smoke", meta=(ClampMin="4", ClampMax="256"))
	int32 MaxPuffs = 64;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Smoke", meta=(ClampMin="0.0"))
	float PuffsPerSecondPerWheel = 12.0f;

	/** No smoke below this speed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Smoke", meta=(ClampMin="0.0", Units="km/h"))
	float SmokeMinSpeedKmh = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Smoke", meta=(ClampMin="0.1", Units="s"))
	float PuffLifeSeconds = 1.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Smoke", meta=(ClampMin="0.05"))
	float PuffStartSizeMeters = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Smoke", meta=(ClampMin="0.05"))
	float PuffEndSizeMeters = 3.2f;

	/** Height above the tire contact point where a puff starts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Smoke", meta=(ClampMin="0.0"))
	float PuffSpawnHeightMeters = 0.35f;

	/** Upward drift, meters per second. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Smoke", meta=(ClampMin="0.0"))
	float PuffRiseSpeed = 0.7f;

	/** Share of the car's velocity a new puff keeps. High, so the smoke stays behind the car in the chase camera instead of
	 *  falling behind the camera at drift speed (owner playtest 2026-11-30: 60-190 km/h drifts showed no smoke). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Smoke", meta=(ClampMin="0.0", ClampMax="1.0"))
	float PuffInheritVelocity = 0.9f;

	/** Random start speed, meters per second, so the puffs spread. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Smoke", meta=(ClampMin="0.0"))
	float PuffSpreadSpeed = 0.8f;

	/** How fast a puff's own speed dies away, per second. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Smoke", meta=(ClampMin="0.0"))
	float PuffDrag = 0.5f;

	/** Share of a puff's life spent fading in; the rest fades out. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Smoke", meta=(ClampMin="0.01", ClampMax="0.9"))
	float PuffFadeInShare = 0.15f;

	/** Pale blue-grey, so it reads against the night and takes the city's blue light. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Smoke")
	FLinearColor SmokeColor = FLinearColor(0.42f, 0.46f, 0.55f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Smoke", meta=(ClampMin="0.0", ClampMax="1.0"))
	float SmokeOpacity = 0.5f;
};

class UChaosWheeledVehicleMovementComponent;

namespace DSDriftFX
{
	/** Indices of the rear wheels by axle type; a car without axle types gives its last two wheels. */
	void FindRearWheels(UChaosWheeledVehicleMovementComponent& Movement, TArray<int32>& OutIndices);
}
