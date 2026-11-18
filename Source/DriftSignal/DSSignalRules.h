// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/** How many named signals are registered, and how many of those are locked. */
struct FDSSignalCount
{
	int32 Registered = 0;
	int32 Locked = 0;
};

/** Ending card. Idle has not started. Showing is on screen. Dismissed stays up until a reset. */
enum class EDSEndingState : uint8
{
	Idle,
	Showing,
	Dismissed
};

/**
 * Pure signal progress. No world and no UObject, so automation tests call it directly.
 * The subsystem is the only gameplay caller.
 */
struct FDSSignalRules
{
	/** True when every other named signal is locked. No other signals means the last one may lock. */
	static bool CanLockLastTransmission(int32 OtherSignals, int32 OtherSignalsLocked);

	/** None is ignored. A locked id counts only when it is also in the registered list. */
	static FDSSignalCount Count(const TArray<FName>& RegisteredIds, const TArray<FName>& LockedIds);

	/**
	 * A new lock of a last transmission moves Idle to Showing.
	 * Showing and Dismissed stay put, so a second last id does not replay the card.
	 * Any other new lock leaves the state alone.
	 */
	static EDSEndingState NoteNewLock(EDSEndingState Current, bool bIsLastTransmission);

	/** Showing becomes Dismissed. Idle and Dismissed stay. */
	static EDSEndingState Dismiss(EDSEndingState Current);

	static EDSEndingState Reset();
};
