// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DSDriftComponent.h"
#include "Engine/DataAsset.h"
#include "DSSignalData.generated.h"

class USoundBase;

/**
 * One radio transmission. The zone reads these numbers; they are not buried in the zone tick.
 */
UCLASS(BlueprintType)
class UDSSignalData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal")
	FName SignalId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal")
	FText DisplayName;

	/** Band the player must hold. None never counts as correct. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal")
	EDSDriftBand RequiredBand = EDSDriftBand::Mid;

	/** Seconds of a required-band drift that take clarity from 0 to 1. Other bands use WrongBandRate of this pace. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal", meta=(ClampMin="0.0", UIMin="0.0"))
	float LockSeconds = 2.0f;

	/** Share of the required-band rate earned while drifting in any other band. 0.4 means 40 percent. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal", meta=(ClampMin="0.0", UIMin="0.0"))
	float WrongBandRate = 0.4f;

	/** Clarity lost per second while not drifting. A drift does not decay. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal", meta=(ClampMin="0.0", UIMin="0.0"))
	float ClarityDecayPerSecond = 0.1f;

	/** Clarity removed once when a spin starts. Later frames of the same spin do not pay it again. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal", meta=(ClampMin="0.0", ClampMax="1.0", UIMin="0.0", UIMax="1.0"))
	float SpinPenalty = 0.25f;

	/** Unused. A spin now subtracts SpinPenalty. Kept so a saved asset still loads. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal")
	bool bResetOnSpin = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal")
	TObjectPtr<USoundBase> StaticSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal")
	TObjectPtr<USoundBase> ClearSound;

	/**
	 * Plays once, not spatialized, the moment this signal locks (voice line or music fragment). Not replayed for a lock
	 * loaded from the save. Separate from StaticSound/ClearSound, so the procedural static stays.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal")
	TObjectPtr<USoundBase> LockFragment;

	/** Marks the final signal: it stays too weak until every other signal is locked, and its lock starts the ending. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal")
	bool bIsLastTransmission = false;

	/** Drawn on the ending screen when this signal is the last transmission. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal")
	FText TransmissionText;
};
