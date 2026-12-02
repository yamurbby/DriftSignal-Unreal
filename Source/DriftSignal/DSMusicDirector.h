// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DSMusicDirector.generated.h"

class UAudioComponent;
class UDSMusicSettings;

/**
 * Adaptive music. Every stem in Settings starts at BeginPlay, silent, and loops; each fades in once enough signals
 * are locked (UDSSignalSubsystem::GetLockedCount), and fades out again after a reset. The music ducks while the
 * player is inside an open signal and while a lock fragment plays. Place one in the level.
 */
UCLASS()
class ADSMusicDirector : public AActor
{
	GENERATED_BODY()

public:

	ADSMusicDirector();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Stems and mix. Empty: no music. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Music")
	TObjectPtr<UDSMusicSettings> Settings;

private:

	/** One per layer in Settings, same order; null where a layer has no sound. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UAudioComponent>> Stems;

	/** 0..1 fade of each layer. */
	TArray<float> LayerGains;

	float Duck = 1.0f;

	/** 1 while playing, fades to Settings->EndingShare under the ending screen. */
	float EndingGain = 1.0f;
	bool bWarnedOutOfSync = false;

	void StartAllStems();
	float TargetDuck() const;
};
