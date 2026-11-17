// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DSDriftAssistComponent.generated.h"

class UDSDriftComponent;
class UDSVehicleTuning;
class ADSVehiclePawn;

/**
 * While UDSDriftComponent says the car is drifting, applies a gentle yaw acceleration
 * so a keyboard slide is less likely to spin. Does not run while spinning or reversing,
 * because those are not drifts. Does not add slip, so the player can still straighten.
 */
UCLASS(ClassGroup=(DriftSignal), meta=(BlueprintSpawnableComponent))
class UDSDriftAssistComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UDSDriftAssistComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Yaw acceleration applied this frame, radians per second squared. Zero when assist is idle. */
	float GetLastYawAcceleration() const { return LastYawAcceleration; }

private:

	/** Last yaw acceleration applied, radians per second squared. Zero when assist is idle. */
	float LastYawAcceleration = 0.0f;

	/** 0 while rear grip is reduced, 1 when it has recovered. */
	float HandbrakeGripAlpha = 1.0f;

	bool bHandbrakeGripOverridden = false;

	float ApplyHandbrakeInitiation(ADSVehiclePawn* Vehicle, const UDSVehicleTuning* Tuning, float DeltaTime);
};
