// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "DSLampLightPool.generated.h"

class USpotLightComponent;

/** Light values the pool copies onto every spot light. Filled from UDSNightLookSettings. */
struct FDSLampLightLook
{
	float IntensityCandelas = 220.0f;
	FLinearColor Color = FLinearColor::White;
	float RadiusMeters = 24.0f;
	float OuterConeDegrees = 62.0f;
	float InnerConeDegrees = 30.0f;
	float FadeMeters = 15.0f;
	float UpdateSeconds = 0.1f;
	float FadeSeconds = 0.8f;
};

/**
 * A few downward spot lights shared by many street lamps. Every UpdateSeconds the pool picks the lamps
 * nearest the camera. A light whose lamp is no longer wanted fades out over FadeSeconds, then moves to a
 * wanted lamp and fades in there, so no lamp pops on or off. Lights near the cutoff are also dimmed by
 * distance. No light casts shadows.
 */
UCLASS(ClassGroup=(DriftSignal), meta=(BlueprintSpawnableComponent))
class UDSLampLightPool : public USceneComponent
{
	GENERATED_BODY()

public:

	UDSLampLightPool();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void OnUnregister() override;

	/** World positions of every lamp light, just under each lamp head. */
	void SetLampPoints(const TArray<FVector>& WorldPoints);

	/** Creates or removes lights to match LightCount, then copies the look onto them. */
	void Configure(int32 LightCount, const FDSLampLightLook& InLook);

	int32 GetLampCount() const { return LampPoints.Num(); }
	int32 GetLightCount() const { return Lights.Num(); }

protected:

	UPROPERTY(Transient)
	TArray<TObjectPtr<USpotLightComponent>> Lights;

	TArray<FVector> LampPoints;
	FDSLampLightLook Look;
	float SecondsUntilUpdate = 0.0f;

	/** Per light: lamp index it stands at (INDEX_NONE when free), whether that lamp is still wanted,
	 *  fade level 0..1, and the distance dimming from the last update. */
	TArray<int32> SlotLamp;
	TArray<bool> SlotWanted;
	TArray<float> SlotLevel;
	TArray<float> SlotDistanceFade;

	void AssignNearest();
	void StepFades(float DeltaTime);
	void ResetSlots();
	bool GetViewLocation(FVector& OutLocation) const;
	void ApplyLookTo(USpotLightComponent* Light) const;
};
