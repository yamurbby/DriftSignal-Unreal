// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSNightLookSettings.h"

UDSNightLookSettings::UDSNightLookSettings()
{
	// RTX 3050 4 GB laptop at 1080p is the target. Low must hold 60 fps there.
	Low.LampLights = 4;
	Low.bMoonShadows = false;
	Low.MoonShadowDistanceMeters = 0.0f;
	Low.MoonShadowCascades = 1;
	Low.bScreenSpaceReflections = false;
	Low.ScreenSpaceReflectionQuality = 0.0f;
	Low.bVolumetricFog = false;

	Medium.LampLights = 8;
	Medium.bMoonShadows = true;
	Medium.MoonShadowDistanceMeters = 50.0f;
	Medium.MoonShadowCascades = 2;
	Medium.bScreenSpaceReflections = true;
	Medium.ScreenSpaceReflectionQuality = 40.0f;
	Medium.bVolumetricFog = false;

	High.LampLights = 12;
	High.bMoonShadows = true;
	High.MoonShadowDistanceMeters = 90.0f;
	High.MoonShadowCascades = 3;
	High.bScreenSpaceReflections = true;
	High.ScreenSpaceReflectionQuality = 70.0f;
	High.bVolumetricFog = true;
}

const FDSNightQuality& UDSNightLookSettings::ForLevel(int32 Level) const
{
	switch (Level)
	{
	case 0: return Low;
	case 2: return High;
	default: return Medium;
	}
}
