// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DSDriftComponent.h"
#include "DSHUDCanvasBatch.h"

class AHUD;
class UCanvas;
class UDSHUDStyle;

/** What the dial shows this frame. RequiredBand is None outside a scanned signal zone. */
struct FDSHUDDialInput
{
	float SpeedKmh = 0.0f;
	EDSDriftBand CurrentBand = EDSDriftBand::None;
	EDSDriftBand RequiredBand = EDSDriftBand::None;
	int32 LockedSignals = 0;
	int32 TotalSignals = 0;
	float TimeSeconds = 0.0f;
};

/**
 * Bottom-right radio dial: a half-circle speed arc with notches, the speed in the middle, the three drift band boxes
 * (the current band filled, the required band framed, a match pulsing), and one dot per signal with the n/total count.
 */
class FDSHUDDial
{
public:

	void Draw(AHUD& Hud, UCanvas* Canvas, const UDSHUDStyle& Style, const FDSHUDDialInput& Input);

private:

	FDSHUDCanvasBatch Fill;

	FString SpeedText;
	FString CountText;
	int32 ShownSpeed = -1;
	int32 ShownLocked = -1;
	int32 ShownTotal = -1;
};
