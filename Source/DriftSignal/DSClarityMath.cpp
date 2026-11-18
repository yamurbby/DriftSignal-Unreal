// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSClarityMath.h"

float FDSClarityMath::Step(float Clarity, const FDSClarityInput& Input)
{
	const bool bDrifting = Input.bIsDrifting && !Input.bIsSpinning;
	if (bDrifting)
	{
		const bool bCorrectBand = Input.RequiredBand != EDSDriftBand::None
			&& Input.CurrentBand == Input.RequiredBand;
		const float Rate = bCorrectBand ? 1.0f : FMath::Max(0.0f, Input.WrongBandRate);
		if (Input.LockSeconds <= 0.0f)
		{
			return Rate > 0.0f ? 1.0f : FMath::Clamp(Clarity, 0.0f, 1.0f);
		}
		Clarity += (Input.DeltaTime / Input.LockSeconds) * Rate;
	}
	else if (Input.bSpinStarted)
	{
		Clarity -= FMath::Max(0.0f, Input.SpinPenalty);
	}
	else
	{
		Clarity -= FMath::Max(0.0f, Input.DecayPerSecond) * Input.DeltaTime;
	}

	return FMath::Clamp(Clarity, 0.0f, 1.0f);
}
