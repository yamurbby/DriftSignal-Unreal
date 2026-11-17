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

	/** Seconds of a correct-band drift that take clarity from 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal", meta=(ClampMin="0.0", UIMin="0.0"))
	float LockSeconds = 3.0f;

	/** Clarity lost per second while not drifting. Wrong-band drifts use half of this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal", meta=(ClampMin="0.0", UIMin="0.0"))
	float ClarityDecayPerSecond = 0.5f;

	/** A spin sets clarity back to 0. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal")
	bool bResetOnSpin = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal")
	TObjectPtr<USoundBase> StaticSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal")
	TObjectPtr<USoundBase> ClearSound;

	/** Gift build uses this for the personal ending. The public build swaps the asset. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal")
	bool bIsLastTransmission = false;
};
