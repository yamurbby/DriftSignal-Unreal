// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DSDriftComponent.h"

/** Inputs for one clarity step. The zone fills this from the data asset and the drift component. */
struct FDSClarityInput
{
	float DeltaTime = 0.0f;
	bool bIsDrifting = false;
	bool bIsSpinning = false;
	EDSDriftBand CurrentBand = EDSDriftBand::None;
	EDSDriftBand RequiredBand = EDSDriftBand::None;
	float LockSeconds = 2.0f;
	float DecayPerSecond = 0.1f;
	/** Share of the correct-band rate earned by a drift in any other band. */
	float WrongBandRate = 0.4f;
	/** Clarity removed once, on the step where a spin starts. */
	float SpinPenalty = 0.25f;
	/** True only on the first step of a spin. Later spin steps do not pay the penalty again. */
	bool bSpinStarted = false;
};

/** Pure clarity step. No UObject, so automation tests can call it without a world. */
struct FDSClarityMath
{
	/**
	 * Returns clarity in 0..1.
	 * Any drift adds clarity: the required band at dt/LockSeconds, any other band at that rate times WrongBandRate.
	 * A drift does not decay. Out of a drift, clarity falls by DecayPerSecond. A new spin subtracts SpinPenalty once.
	 */
	static float Step(float Clarity, const FDSClarityInput& Input);
};
