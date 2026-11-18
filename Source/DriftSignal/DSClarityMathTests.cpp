// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "DSClarityMath.h"

namespace DSClarityTest
{
	FDSClarityInput Drifting(EDSDriftBand Current, EDSDriftBand Required, float DeltaTime)
	{
		FDSClarityInput Input;
		Input.DeltaTime = DeltaTime;
		Input.bIsDrifting = true;
		Input.CurrentBand = Current;
		Input.RequiredBand = Required;
		Input.LockSeconds = 2.0f;
		Input.DecayPerSecond = 0.1f;
		Input.WrongBandRate = 0.4f;
		Input.SpinPenalty = 0.25f;
		return Input;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDSClarityCorrectBandTest,
	"DriftSignal.Clarity.CorrectBand",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDSClarityCorrectBandTest::RunTest(const FString& Parameters)
{
	const FDSClarityInput Input = DSClarityTest::Drifting(EDSDriftBand::Mid, EDSDriftBand::Mid, 2.0f);
	TestEqual(TEXT("required band reaches 1 in LockSeconds"), FDSClarityMath::Step(0.0f, Input), 1.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDSClarityWrongBandTest,
	"DriftSignal.Clarity.WrongBand",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDSClarityWrongBandTest::RunTest(const FString& Parameters)
{
	const FDSClarityInput Input = DSClarityTest::Drifting(EDSDriftBand::Shallow, EDSDriftBand::Deep, 2.0f);
	TestEqual(TEXT("any other drift band adds at WrongBandRate"), FDSClarityMath::Step(0.0f, Input), 0.4f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDSClaritySpinPenaltyTest,
	"DriftSignal.Clarity.SpinPenalty",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDSClaritySpinPenaltyTest::RunTest(const FString& Parameters)
{
	FDSClarityInput Started = DSClarityTest::Drifting(EDSDriftBand::Mid, EDSDriftBand::Mid, 1.0f);
	Started.bIsDrifting = false;
	Started.bIsSpinning = true;
	Started.bSpinStarted = true;
	TestEqual(TEXT("a new spin removes SpinPenalty"), FDSClarityMath::Step(0.8f, Started), 0.55f);

	FDSClarityInput Held = Started;
	Held.bSpinStarted = false;
	TestEqual(TEXT("holding the spin does not pay the penalty again"), FDSClarityMath::Step(0.55f, Held), 0.45f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDSClarityClampTest,
	"DriftSignal.Clarity.Clamps",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDSClarityClampTest::RunTest(const FString& Parameters)
{
	const FDSClarityInput Gain = DSClarityTest::Drifting(EDSDriftBand::Deep, EDSDriftBand::Deep, 30.0f);
	TestEqual(TEXT("clarity does not pass 1"), FDSClarityMath::Step(0.9f, Gain), 1.0f);

	FDSClarityInput Loss;
	Loss.DeltaTime = 10.0f;
	Loss.DecayPerSecond = 0.1f;
	TestEqual(TEXT("clarity does not pass 0"), FDSClarityMath::Step(0.1f, Loss), 0.0f);

	FDSClarityInput DriftHold = DSClarityTest::Drifting(EDSDriftBand::Shallow, EDSDriftBand::Deep, 1.0f);
	TestEqual(TEXT("a drift does not decay"), FDSClarityMath::Step(0.5f, DriftHold), 0.7f);

	FDSClarityInput Idle;
	Idle.DeltaTime = 2.0f;
	Idle.DecayPerSecond = 0.1f;
	TestEqual(TEXT("out of a drift, clarity decays at DecayPerSecond"), FDSClarityMath::Step(0.5f, Idle), 0.3f);
	return true;
}
