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
		Input.LockSeconds = 3.0f;
		Input.DecayPerSecond = 0.5f;
		Input.bResetOnSpin = true;
		return Input;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDSClarityCorrectBandTest,
	"DriftSignal.Clarity.CorrectBand",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDSClarityCorrectBandTest::RunTest(const FString& Parameters)
{
	const FDSClarityInput Input = DSClarityTest::Drifting(EDSDriftBand::Mid, EDSDriftBand::Mid, 3.0f);
	TestEqual(TEXT("correct band reaches 1 in LockSeconds"), FDSClarityMath::Step(0.0f, Input), 1.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDSClarityWrongBandTest,
	"DriftSignal.Clarity.WrongBand",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDSClarityWrongBandTest::RunTest(const FString& Parameters)
{
	const FDSClarityInput Input = DSClarityTest::Drifting(EDSDriftBand::Shallow, EDSDriftBand::Deep, 1.0f);
	TestEqual(TEXT("wrong band decays at half the tuned rate"), FDSClarityMath::Step(1.0f, Input), 0.75f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDSClaritySpinResetTest,
	"DriftSignal.Clarity.SpinResets",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDSClaritySpinResetTest::RunTest(const FString& Parameters)
{
	FDSClarityInput Input = DSClarityTest::Drifting(EDSDriftBand::Mid, EDSDriftBand::Mid, 3.0f);
	Input.bIsSpinning = true;
	TestEqual(TEXT("spin resets clarity"), FDSClarityMath::Step(0.8f, Input), 0.0f);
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
	Loss.DecayPerSecond = 0.5f;
	TestEqual(TEXT("clarity does not pass 0"), FDSClarityMath::Step(0.1f, Loss), 0.0f);
	return true;
}
