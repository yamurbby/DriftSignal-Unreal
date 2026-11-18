// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DSNightLook.generated.h"

class UDirectionalLightComponent;
class UDSLampLightPool;
class UDSNightLookSettings;
class UExponentialHeightFogComponent;
class UPostProcessComponent;
class USkyLightComponent;
class UTextureCube;

/**
 * The night: moon, ambient sky light, height fog (which also paints the sky), and an unbound post
 * process with fixed exposure. It also owns the street-lamp light pool. Place one in the level at
 * the origin. Values come from Settings, or from UDSNightLookSettings defaults when Settings is empty.
 *
 * The in-game graphics level (Low / Medium / High) is read from UGameUserSettings and polled, so a
 * change in the menu applies without a restart.
 */
UCLASS()
class ADSNightLook : public AActor
{
	GENERATED_BODY()

public:

	ADSNightLook();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Optional data asset. Empty uses the class defaults of UDSNightLookSettings. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Night")
	TObjectPtr<UDSNightLookSettings> Settings;

	/** Graphics level shown in the editor viewport. Play uses the menu's level. 0 Low, 1 Medium, 2 High. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Night", meta=(ClampMin="0", ClampMax="2"))
	int32 EditorPreviewLevel = 1;

	/**
	 * At play, turn off every other directional light, sky light, height fog, and sky atmosphere in
	 * the level, so the old daylight setup cannot fight the night. Signal beacons are point lights and stay.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Night")
	bool bTurnOffOtherSkyLighting = true;

	/** Seconds between checks of the graphics level. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Night", meta=(ClampMin="0.1"))
	float QualityPollSeconds = 0.5f;

	/** Flat cubemap the sky light uses. The sky light color tints it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Night")
	TObjectPtr<UTextureCube> AmbientCubemap;

	/** Applies every value for a graphics level. Called on play, on a level change, and in the editor. */
	UFUNCTION(BlueprintCallable, Category="Night")
	void ApplyLook(int32 QualityLevel);

protected:

	UPROPERTY(VisibleAnywhere, Category="Night")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category="Night")
	TObjectPtr<UDirectionalLightComponent> Moon;

	UPROPERTY(VisibleAnywhere, Category="Night")
	TObjectPtr<USkyLightComponent> SkyLight;

	UPROPERTY(VisibleAnywhere, Category="Night")
	TObjectPtr<UExponentialHeightFogComponent> Fog;

	UPROPERTY(VisibleAnywhere, Category="Night")
	TObjectPtr<UPostProcessComponent> PostProcess;

	UPROPERTY(VisibleAnywhere, Category="Night")
	TObjectPtr<UDSLampLightPool> LampPool;

	int32 AppliedLevel = INDEX_NONE;
	float SecondsUntilQualityPoll = 0.0f;

	const UDSNightLookSettings& GetSettings() const;
	static int32 ReadGraphicsLevel();
	void TurnOffOtherSkyLighting();
	void CollectLampPoints();
};
