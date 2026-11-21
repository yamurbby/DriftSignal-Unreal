// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSNightLook.h"
#include "DSGrayboxBuilder.h"
#include "DSLampLightPool.h"
#include "DSNightLookSettings.h"
#include "DriftSignal.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/TextureCube.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameUserSettings.h"
#include "UObject/ConstructorHelpers.h"

namespace DSNight
{
	constexpr float CentimetersPerMeter = 100.0f;
}

ADSNightLook::ADSNightLook()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
	// The graphics menu lives in the pause screen, so the quality poll must run while paused.
	PrimaryActorTick.bTickEvenWhenPaused = true;

	Root =CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	SetRootComponent(Root);

	Moon = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Moon"));
	Moon->SetupAttachment(Root);
	Moon->SetMobility(EComponentMobility::Movable);
	Moon->SetAtmosphereSunLight(false);

	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetupAttachment(Root);
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->SourceType = SLS_SpecifiedCubemap;
	SkyLight->bLowerHemisphereIsBlack = false;
	SkyLight->SetRealTimeCapture(false);

	Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Fog"));
	Fog->SetupAttachment(Root);

	PostProcess = CreateDefaultSubobject<UPostProcessComponent>(TEXT("PostProcess"));
	PostProcess->SetupAttachment(Root);
	PostProcess->bUnbound = true;

	LampPool = CreateDefaultSubobject<UDSLampLightPool>(TEXT("LampPool"));
	LampPool->SetupAttachment(Root);

	static ConstructorHelpers::FObjectFinder<UTextureCube> GrayCube(TEXT("/Engine/EngineResources/GrayTextureCube.GrayTextureCube"));
	if (GrayCube.Succeeded())
	{
		AmbientCubemap = GrayCube.Object;
	}
}

const UDSNightLookSettings& ADSNightLook::GetSettings() const
{
	return Settings != nullptr ? *Settings : *GetDefault<UDSNightLookSettings>();
}

int32 ADSNightLook::ReadGraphicsLevel()
{
	// The graphics menu calls SetOverallScalabilityLevel with 0, 1, or 2. A custom mix reads -1.
	const UGameUserSettings* UserSettings = UGameUserSettings::GetGameUserSettings();
	return UserSettings != nullptr ? UserSettings->GetOverallScalabilityLevel() : 1;
}

void ADSNightLook::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	const UWorld* World = GetWorld();
	if (World == nullptr || !World->IsGameWorld())
	{
		ApplyLook(EditorPreviewLevel);
	}
}

void ADSNightLook::BeginPlay()
{
	Super::BeginPlay();
	if (bTurnOffOtherSkyLighting)
	{
		TurnOffOtherSkyLighting();
	}
	CollectLampPoints();
	AppliedLevel = INDEX_NONE;
	SecondsUntilQualityPoll = 0.0f;
	ApplyLook(ReadGraphicsLevel());
}

void ADSNightLook::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	SecondsUntilQualityPoll -= DeltaSeconds;
	if (SecondsUntilQualityPoll > 0.0f)
	{
		return;
	}
	SecondsUntilQualityPoll = QualityPollSeconds;

	const int32 Level = ReadGraphicsLevel();
	if (Level != AppliedLevel)
	{
		ApplyLook(Level);
	}
}

void ADSNightLook::ApplyLook(int32 QualityLevel)
{
	const UDSNightLookSettings& S = GetSettings();
	const FDSNightQuality& Q = S.ForLevel(QualityLevel);
	AppliedLevel = QualityLevel;

	if (Moon != nullptr)
	{
		Moon->SetRelativeRotation(S.MoonRotation);
		Moon->SetIntensity(S.MoonIntensityLux);
		Moon->SetLightColor(S.MoonColor);
		Moon->SetCastShadows(Q.bMoonShadows);
		Moon->SetDynamicShadowDistanceMovableLight(Q.MoonShadowDistanceMeters * DSNight::CentimetersPerMeter);
		Moon->SetDynamicShadowCascades(Q.MoonShadowCascades);
	}

	if (SkyLight != nullptr)
	{
		if (AmbientCubemap != nullptr && SkyLight->Cubemap != AmbientCubemap)
		{
			SkyLight->SetCubemap(AmbientCubemap);
		}
		SkyLight->SetIntensity(S.SkyLightIntensity);
		SkyLight->SetLightColor(S.SkyLightColor);
		SkyLight->SetLowerHemisphereColor(S.SkyLowerHemisphereColor);
	}

	if (Fog != nullptr)
	{
		Fog->SetFogInscatteringColor(S.FogColor);
		Fog->SetFogDensity(S.FogDensity);
		Fog->SetFogHeightFalloff(S.FogHeightFalloff);
		Fog->SetStartDistance(S.FogStartDistanceMeters * DSNight::CentimetersPerMeter);
		Fog->SetFogMaxOpacity(S.FogMaxOpacity);
		Fog->SetFogCutoffDistance(S.FogCutoffDistanceMeters * DSNight::CentimetersPerMeter);
		Fog->SetVolumetricFog(Q.bVolumetricFog);

		FExponentialHeightFogData HighLayer;
		HighLayer.FogDensity = S.HighFogDensity;
		HighLayer.FogHeightFalloff = S.HighFogHeightFalloff;
		HighLayer.FogHeightOffset = 0.0f;
		Fog->SetSecondFogData(HighLayer);
	}

	if (PostProcess != nullptr)
	{
		FPostProcessSettings& P = PostProcess->Settings;

		// Fixed exposure, so driving from a lamp into the dark does not pump the image.
		P.bOverride_AutoExposureMethod = true;
		P.AutoExposureMethod = AEM_Manual;
		P.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
		P.AutoExposureApplyPhysicalCameraExposure = false;
		P.bOverride_AutoExposureBias = true;
		P.AutoExposureBias = S.ExposureCompensation;

		P.bOverride_BloomIntensity = true;
		P.BloomIntensity = S.BloomIntensity;
		P.bOverride_BloomThreshold = true;
		P.BloomThreshold = S.BloomThreshold;

		P.bOverride_SceneColorTint = true;
		P.SceneColorTint = S.SceneTint;
		P.bOverride_ColorSaturation = true;
		P.ColorSaturation = FVector4(S.Saturation, S.Saturation, S.Saturation, 1.0f);
		P.bOverride_ColorContrast = true;
		P.ColorContrast = FVector4(S.Contrast, S.Contrast, S.Contrast, 1.0f);
		P.bOverride_VignetteIntensity = true;
		P.VignetteIntensity = S.Vignette;

		// No Lumen at runtime whatever the project default is. Wet roads use screen-space reflections.
		P.bOverride_DynamicGlobalIlluminationMethod = true;
		P.DynamicGlobalIlluminationMethod = EDynamicGlobalIlluminationMethod::None;
		P.bOverride_ReflectionMethod = true;
		P.ReflectionMethod = Q.bScreenSpaceReflections ? EReflectionMethod::ScreenSpace : EReflectionMethod::None;
		P.bOverride_ScreenSpaceReflectionIntensity = true;
		P.ScreenSpaceReflectionIntensity = Q.bScreenSpaceReflections ? S.ScreenSpaceReflectionIntensity : 0.0f;
		P.bOverride_ScreenSpaceReflectionQuality = true;
		P.ScreenSpaceReflectionQuality = Q.ScreenSpaceReflectionQuality;
	}

	if (LampPool != nullptr)
	{
		const UWorld* World = GetWorld();
		const bool bPlaying = World != nullptr && World->IsGameWorld();
		FDSLampLightLook LampLook;
		LampLook.IntensityCandelas = S.LampIntensityCandelas;
		LampLook.Color = S.LampColor;
		LampLook.RadiusMeters = S.LampRadiusMeters;
		LampLook.OuterConeDegrees = S.LampOuterConeDegrees;
		LampLook.InnerConeDegrees = S.LampInnerConeDegrees;
		LampLook.FadeMeters = S.LampFadeMeters;
		LampLook.UpdateSeconds = S.LampUpdateSeconds;
		LampLook.FadeSeconds = S.LampFadeSeconds;
		// The editor viewport gets no pooled lights. They follow the play camera only.
		LampPool->Configure(bPlaying ? Q.LampLights : 0, LampLook);
	}
}

void ADSNightLook::TurnOffOtherSkyLighting()
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}

	int32 TurnedOff = 0;
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Other = *It;
		if (Other == nullptr || Other == this)
		{
			continue;
		}

		TInlineComponentArray<USceneComponent*> Components(Other);
		for (USceneComponent* Component : Components)
		{
			const bool bSky = Component != nullptr
				&& (Component->IsA<UDirectionalLightComponent>()
					|| Component->IsA<USkyLightComponent>()
					|| Component->IsA<UExponentialHeightFogComponent>()
					|| Component->IsA<USkyAtmosphereComponent>());
			if (bSky && Component->IsVisible())
			{
				Component->SetVisibility(false);
				UE_LOG(LogDriftSignal, Log, TEXT("Night look turned off %s on %s"), *Component->GetClass()->GetName(), *Other->GetName());
				++TurnedOff;
			}
		}
	}

	if (TurnedOff > 0)
	{
		UE_LOG(LogDriftSignal, Warning, TEXT("Night look turned off %d other sky or fog components for play. Delete them from the level to match the editor view."), TurnedOff);
	}
}

void ADSNightLook::CollectLampPoints()
{
	TArray<FVector> Points;
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ADSGrayboxBuilder> It(World); It; ++It)
		{
			It->AppendLampLightWorldPoints(Points);
		}
	}
	if (LampPool != nullptr)
	{
		LampPool->SetLampPoints(Points);
	}
	UE_LOG(LogDriftSignal, Log, TEXT("Night look found %d street lamps."), Points.Num());
}
