// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DSNightLookSettings.generated.h"

/** What one graphics level (Low, Medium, High) is allowed to cost. */
USTRUCT(BlueprintType)
struct FDSNightQuality
{
	GENERATED_BODY()

	/** Street lamp spot lights lit at once, nearest to the camera first. The lamp heads glow either way. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quality", meta=(ClampMin="0", ClampMax="32"))
	int32 LampLights = 8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quality")
	bool bMoonShadows = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quality", meta=(ClampMin="0.0"))
	float MoonShadowDistanceMeters = 60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quality", meta=(ClampMin="1", ClampMax="4"))
	int32 MoonShadowCascades = 2;

	/** Screen-space reflections, the wet-asphalt look. Off means no global reflection method. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quality")
	bool bScreenSpaceReflections = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quality", meta=(ClampMin="0.0", ClampMax="100.0"))
	float ScreenSpaceReflectionQuality = 50.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quality")
	bool bVolumetricFog = false;
};

/**
 * Night look values for ADSNightLook. Make an asset of this class to tune without a recompile.
 * With no asset assigned, ADSNightLook uses these C++ defaults.
 * Colors follow the project rule: dark night purple for ground and sky, electric blue for city light,
 * signal orange stays on the signals only.
 */
UCLASS(BlueprintType)
class UDSNightLookSettings : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:

	UDSNightLookSettings();

	// Moon

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moon")
	FRotator MoonRotation = FRotator(-38.0f, 35.0f, 0.0f);

	/** Lux. The +3 exposure multiplies it about x8 and the screen is sRGB, so 0.3 already reads as moonlight. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moon", meta=(ClampMin="0.0"))
	float MoonIntensityLux = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Moon")
	FLinearColor MoonColor = FLinearColor(0.62f, 0.66f, 1.0f);

	// Sky light (ambient). Lights a flat gray cubemap, so this color is the whole ambient tint.
	// It is also what wet roads reflect at low angles, and the +3 exposure multiplies it about x8. Keep it low.

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sky Light", meta=(ClampMin="0.0"))
	float SkyLightIntensity = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sky Light")
	FLinearColor SkyLightColor = FLinearColor(0.30f, 0.20f, 0.50f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sky Light")
	FLinearColor SkyLowerHemisphereColor = FLinearColor(0.03f, 0.02f, 0.05f);

	// Fog. With no sky atmosphere the fog also paints the sky: purple at the horizon, darker overhead.
	// Fog color is scene luminance, so the exposure bias (+3, about x8) brightens it too. Keep it very dark.

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Fog")
	FLinearColor FogColor = FLinearColor(0.016f, 0.009f, 0.032f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Fog", meta=(ClampMin="0.0"))
	float FogDensity = 0.02f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Fog", meta=(ClampMin="0.001"))
	float FogHeightFalloff = 0.12f;

	/** Meters from the camera before fog starts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Fog", meta=(ClampMin="0.0"))
	float FogStartDistanceMeters = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Fog", meta=(ClampMin="0.0", ClampMax="1.0"))
	float FogMaxOpacity = 0.85f;

	/** Meters from the camera past which nothing is fogged, so the sky sphere keeps its own colors. 0 fogs everything. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Fog", meta=(ClampMin="0.0"))
	float FogCutoffDistanceMeters = 5000.0f;

	/** A thin high layer so the sky overhead stays dark purple instead of black. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Fog", meta=(ClampMin="0.0"))
	float HighFogDensity = 0.0015f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Fog", meta=(ClampMin="0.0001"))
	float HighFogHeightFalloff = 0.01f;

	// Post process

	/** Manual exposure without the physical camera: EV100 0 plus this many stops. Higher is brighter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Post Process", meta=(UIMin="-6.0", UIMax="10.0"))
	float ExposureCompensation = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Post Process", meta=(ClampMin="0.0"))
	float BloomIntensity = 0.9f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Post Process", meta=(ClampMin="-1.0"))
	float BloomThreshold = -1.0f;

	/** Multiplies the final image. A light purple-blue keeps shadows cool without painting everything. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Post Process")
	FLinearColor SceneTint = FLinearColor(0.94f, 0.92f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Post Process", meta=(ClampMin="0.0", ClampMax="2.0"))
	float Saturation = 0.9f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Post Process", meta=(ClampMin="0.0", ClampMax="2.0"))
	float Contrast = 1.08f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Post Process", meta=(ClampMin="0.0", ClampMax="1.0"))
	float Vignette = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Post Process", meta=(ClampMin="0.0", ClampMax="100.0"))
	float ScreenSpaceReflectionIntensity = 100.0f;

	// Street lamps (the spot lights; the lamp meshes come from ADSGrayboxBuilder)

	/** Candelas. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lamps", meta=(ClampMin="0.0"))
	float LampIntensityCandelas = 220.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lamps")
	FLinearColor LampColor = FLinearColor(0.62f, 0.80f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lamps", meta=(ClampMin="1.0"))
	float LampRadiusMeters = 24.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lamps", meta=(ClampMin="1.0", ClampMax="89.0"))
	float LampOuterConeDegrees = 62.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lamps", meta=(ClampMin="0.0", ClampMax="89.0"))
	float LampInnerConeDegrees = 30.0f;

	/** A light fades out over this distance before it is handed to a closer lamp, so it does not pop. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lamps", meta=(ClampMin="0.0"))
	float LampFadeMeters = 15.0f;

	/** Seconds between nearest-lamp updates. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lamps", meta=(ClampMin="0.02"))
	float LampUpdateSeconds = 0.1f;

	/** Seconds a lamp light takes to fade in at a lamp the car comes near, and to fade out before it moves on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lamps", meta=(ClampMin="0.0"))
	float LampFadeSeconds = 0.8f;

	// Graphics levels. Index 0 Low, 1 Medium, 2 High, matching the in-game graphics menu.

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Quality")
	FDSNightQuality Low;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Quality")
	FDSNightQuality Medium;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Quality")
	FDSNightQuality High;

	/** Level 0, 1, or 2. Anything else (a custom scalability mix) reads as Medium. */
	const FDSNightQuality& ForLevel(int32 Level) const;
};
