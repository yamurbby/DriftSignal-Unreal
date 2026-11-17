// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSClarityMath.h"

namespace DSClarity
{
	/** The design rule: a drift in the wrong band loses clarity at half the tuned decay. */
	constexpr float WrongBandDecayScale = 0.5f;
}

float FDSClarityMath::Step(float Clarity, const FDSClarityInput& Input)
{
	if (Input.bIsSpinning && Input.bResetOnSpin)
	{
		return 0.0f;
	}

	const bool bCorrectBand = Input.bIsDrifting
		&& !Input.bIsSpinning
		&& Input.RequiredBand != EDSDriftBand::None
		&& Input.CurrentBand == Input.RequiredBand;

	if (bCorrectBand)
	{
		if (Input.LockSeconds <= 0.0f)
		{
			return 1.0f;
		}
		Clarity += Input.DeltaTime / Input.LockSeconds;
	}
	else if (Input.bIsDrifting && !Input.bIsSpinning)
	{
		Clarity -= Input.DecayPerSecond * DSClarity::WrongBandDecayScale * Input.DeltaTime;
	}
	else
	{
		Clarity -= Input.DecayPerSecond * Input.DeltaTime;
	}

	return FMath::Clamp(Clarity, 0.0f, 1.0f);
}
