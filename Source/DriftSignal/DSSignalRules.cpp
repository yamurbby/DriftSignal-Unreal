// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSSignalRules.h"

bool FDSSignalRules::CanLockLastTransmission(int32 OtherSignals, int32 OtherSignalsLocked)
{
	return OtherSignalsLocked >= FMath::Max(0, OtherSignals);
}

FDSSignalCount FDSSignalRules::Count(const TArray<FName>& RegisteredIds, const TArray<FName>& LockedIds)
{
	FDSSignalCount Result;
	for (const FName& Id : RegisteredIds)
	{
		if (Id.IsNone() || LockedIds.Contains(Id))
		{
			continue;
		}
		++Result.Registered;
	}

	for (const FName& Id : RegisteredIds)
	{
		if (!Id.IsNone() && LockedIds.Contains(Id))
		{
			++Result.Registered;
			++Result.Locked;
		}
	}
	return Result;
}

EDSEndingState FDSSignalRules::NoteNewLock(EDSEndingState Current, bool bIsLastTransmission)
{
	if (bIsLastTransmission && Current == EDSEndingState::Idle)
	{
		return EDSEndingState::Showing;
	}
	return Current;
}

EDSEndingState FDSSignalRules::Dismiss(EDSEndingState Current)
{
	return Current == EDSEndingState::Showing ? EDSEndingState::Dismissed : Current;
}

EDSEndingState FDSSignalRules::Reset()
{
	return EDSEndingState::Idle;
}
