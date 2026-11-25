// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class UCanvas;
class UWorld;
class APawn;

/** Look of the minimap. ADSHUD fills it from its config values. */
struct FDSMinimapStyle
{
	/** Longest side of the map area, pixels. */
	float SizePixels = 280.0f;
	/** Distance from the bottom-left screen corner, pixels. */
	float MarginPixels = 24.0f;
	/** Turns the whole map. 0 has world +X to the right and +Y down. */
	float RotationDegrees = 180.0f;
	/** World space added around the roads and signals, meters. */
	float PaddingMeters = 25.0f;

	FLinearColor Panel;
	FLinearColor Road;
	FLinearColor Building;
	FLinearColor OpenSignal;
	FLinearColor LockedSignal;
	FLinearColor Car;
};

/**
 * Bottom-left canvas minimap: the whole district, not scrolling, from ADSGrayboxBuilder roads and boxes, the signal zones
 * from UDSSignalSubsystem, and the car as a triangle. Draws nothing when the level has no builder.
 */
namespace DSMinimap
{
	void Draw(UCanvas* Canvas, UWorld* World, const APawn* Car, const FDSMinimapStyle& Style);
}
