// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "DSSignalSubsystem.generated.h"

class ADSSignalZone;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDSAnySignalLockedSignature, FName, SignalId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDSAllSignalsLockedSignature);

/**
 * Tracks which signals are locked for this world and writes that set to a save slot.
 * Zones register themselves. The drift telemetry reads the signal the player is inside.
 */
UCLASS()
class UDSSignalSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	void RegisterZone(ADSSignalZone* Zone);
	void UnregisterZone(ADSSignalZone* Zone);

	/** Records a new lock, saves, and broadcasts. A repeat id does not broadcast again. */
	void NotifyLocked(FName SignalId);

	bool IsLocked(FName SignalId) const;

	void SetObservedSignal(FName SignalId, float Clarity);
	void ClearObservedSignal(FName SignalId);

	/** True when no other occupied zone is nearer the pawn. Ties keep the earlier registration. */
	bool IsClosestOccupiedZone(const ADSSignalZone* Zone, const AActor* Pawn) const;

	/** True while any registered zone plays its lock fragment. The music ducks under it. */
	bool IsAnyFragmentPlaying() const;

	/** Stops every zone's radio. Used when the title or pause menu is up and ticks may be frozen. */
	void SilenceZones();

	/** Zone the player is inside, or null. The HUD reads clarity and the required band from it. */
	ADSSignalZone* GetObservedZone() const;

	FName GetObservedSignalId() const { return ObservedSignalId; }
	float GetObservedClarity() const { return ObservedClarity; }

	/** Registered zones in this level, and how many of those are locked. */
	int32 GetSignalCount() const;
	int32 GetLockedCount() const;

	/** A last transmission stays locked out until every other registered signal is locked. */
	bool CanLockZone(const ADSSignalZone* Zone) const;

	/** For a last transmission: how many other registered signals are still open. 0 for any other zone. */
	int32 GetSignalsLeftBefore(const ADSSignalZone* Zone) const;

	bool IsEndingReady() const { return bEndingReady && !bEndingDismissed; }
	FText GetEndingText() const { return EndingText; }
	/** Seconds of the last transmission's lock fragment (its voice); 0 when it has none. The message typing follows it. */
	float GetEndingVoiceSeconds() const { return EndingVoiceSeconds; }
	void DismissEnding();

	/** Empties the save and turns every beacon back to orange. */
	void ResetAllSignals();

	void GetLockedDisplayNames(TArray<FString>& OutNames) const;

	/** Zones in registration order. Index is 0-based. */
	ADSSignalZone* GetRegisteredZone(int32 Index) const;
	int32 GetRegisteredZoneCount() const { return Zones.Num(); }

	/** Locks every registered signal except a last transmission. Does not start the ending. */
	void UnlockAllExceptLast();

	UPROPERTY(BlueprintAssignable, Category="Signal")
	FDSAnySignalLockedSignature OnAnySignalLocked;

	UPROPERTY(BlueprintAssignable, Category="Signal")
	FDSAllSignalsLockedSignature OnAllSignalsLocked;

private:

	void LoadLockedIds();
	void SaveLockedIds() const;
	void BroadcastIfAllLocked();

	UPROPERTY()
	TArray<TObjectPtr<ADSSignalZone>> Zones;

	UPROPERTY()
	TArray<FName> LockedIds;

	FName ObservedSignalId = NAME_None;
	float ObservedClarity = 0.0f;
	bool bEndingReady = false;
	bool bEndingDismissed = false;
	FText EndingText;
	float EndingVoiceSeconds = 0.0f;
};
