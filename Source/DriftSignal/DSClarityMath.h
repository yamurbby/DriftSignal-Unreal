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
	float LockSeconds = 3.0f;
	float DecayPerSecond = 0.5f;
	bool bResetOnSpin = true;
};

/** Pure clarity step. No UObject, so automation tests can call it without a world. */
struct FDSClarityMath
{
	/** Returns clarity in 0..1. A correct-band drift adds dt/LockSeconds. A wrong-band drift decays at half rate. */
	static float Step(float Clarity, const FDSClarityInput& Input);
};
