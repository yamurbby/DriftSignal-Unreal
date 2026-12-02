// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DSMusicSettings.generated.h"

class USoundBase;

/** One stem of the adaptive music. All stems start together and loop together; a stem is heard once enough signals are locked. */
USTRUCT(BlueprintType)
struct FDSMusicLayer
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Music")
	TObjectPtr<USoundBase> Sound;

	/** Locked signals needed before this stem fades in. The last transmission counts too. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Music", meta=(ClampMin="0"))
	int32 LocksNeeded = 1;

	/** Stem volume once it is in, before the master volume and ducking. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Music", meta=(ClampMin="0.0"))
	float Volume = 1.0f;
};

/**
 * Adaptive music for ADSMusicDirector: stems, fades, and how far the music ducks for the radio.
 * Stem assets must loop and use Virtualization Mode "Play When Silent", or a silent stem restarts out of sync.
 */
UCLASS(BlueprintType)
class UDSMusicSettings : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Music")
	TArray<FDSMusicLayer> Layers;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Music", meta=(ClampMin="0.0"))
	float MasterVolume = 0.8f;

	/** Seconds for a new stem to fade in, or out after a reset. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Music", meta=(ClampMin="0.0"))
	float LayerFadeSeconds = 4.0f;

	/** Music level while the player is inside a signal that is not locked yet, so the static reads. 1 keeps it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Ducking", meta=(ClampMin="0.0", ClampMax="1.0"))
	float InZoneShare = 0.5f;

	/** Music level while a lock fragment plays. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Ducking", meta=(ClampMin="0.0", ClampMax="1.0"))
	float FragmentShare = 0.3f;

	/** Title screen: only the first stem plays, at this share of its volume; the others are silent. 0 keeps the title silent. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Title", meta=(ClampMin="0.0", ClampMax="1.0"))
	float TitleFirstStemShare = 0.35f;

	/** Music level while the last transmission's ending screen is up. 0 fades the music out under it; it comes back after Enter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Ending", meta=(ClampMin="0.0", ClampMax="1.0"))
	float EndingShare = 0.0f;

	/** Seconds for the music to fade to EndingShare once the ending is up, and back after it is dismissed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Ending", meta=(ClampMin="0.0"))
	float EndingFadeSeconds = 6.0f;

	/** Seconds for the ducking to move between levels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Ducking", meta=(ClampMin="0.0"))
	float DuckFadeSeconds = 0.8f;
};
