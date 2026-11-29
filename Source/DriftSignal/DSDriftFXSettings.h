// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DSDriftFXSettings.generated.h"

/**
 * Drift visuals on the car: skid marks (UDSSkidMarkComponent). The car loads DA_DriftFX; without it the class defaults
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
};
