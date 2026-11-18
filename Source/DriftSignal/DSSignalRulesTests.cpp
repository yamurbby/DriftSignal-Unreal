// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "DSSignalRules.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDSSignalLastOpenTest,
	"DriftSignal.Signals.LastTransmissionOpen",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDSSignalLastOpenTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("no other signals means the last one can lock"), FDSSignalRules::CanLockLastTransmission(0, 0));
	TestTrue(TEXT("every other signal locked"), FDSSignalRules::CanLockLastTransmission(4, 4));
	TestFalse(TEXT("one other signal still open"), FDSSignalRules::CanLockLastTransmission(4, 3));
	TestFalse(TEXT("none of the others locked"), FDSSignalRules::CanLockLastTransmission(4, 0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDSSignalCountTest,
	"DriftSignal.Signals.Count",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDSSignalCountTest::RunTest(const FString& Parameters)
{
	const TArray<FName> Registered = { FName(TEXT("A")), NAME_None, FName(TEXT("B")), FName(TEXT("Last")) };
	const TArray<FName> Locked = { FName(TEXT("A")), FName(TEXT("Missing")), NAME_None };
	const FDSSignalCount Count = FDSSignalRules::Count(Registered, Locked);
	TestEqual(TEXT("blank ids are not signals"), Count.Registered, 3);
	TestEqual(TEXT("only a registered lock counts"), Count.Locked, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDSSignalEndingTest,
	"DriftSignal.Signals.Ending",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDSSignalEndingTest::RunTest(const FString& Parameters)
{
	const EDSEndingState Showing = FDSSignalRules::NoteNewLock(EDSEndingState::Idle, true);
	TestEqual(TEXT("a new last transmission shows the ending"), Showing, EDSEndingState::Showing);
	TestEqual(TEXT("another signal does not start the ending"), FDSSignalRules::NoteNewLock(EDSEndingState::Idle, false), EDSEndingState::Idle);
	TestEqual(TEXT("a second last lock does not replay it"), FDSSignalRules::NoteNewLock(Showing, true), EDSEndingState::Showing);

	const EDSEndingState Dismissed = FDSSignalRules::Dismiss(Showing);
	TestEqual(TEXT("dismiss closes the card"), Dismissed, EDSEndingState::Dismissed);
	TestEqual(TEXT("dismiss again stays dismissed"), FDSSignalRules::Dismiss(Dismissed), EDSEndingState::Dismissed);
	TestEqual(TEXT("dismiss before the ending does nothing"), FDSSignalRules::Dismiss(EDSEndingState::Idle), EDSEndingState::Idle);
	TestEqual(TEXT("a later last lock does not reopen a dismissed card"), FDSSignalRules::NoteNewLock(Dismissed, true), EDSEndingState::Dismissed);
	TestEqual(TEXT("reset returns to idle"), FDSSignalRules::Reset(), EDSEndingState::Idle);
	return true;
}
