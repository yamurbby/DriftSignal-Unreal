// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DSDriftComponent.h"
#include "DSScriptedInputComponent.generated.h"

class UChaosVehicleMovementComponent;

/** One timed set of vehicle inputs. */
USTRUCT()
struct FDSScriptedInputStep
{
	GENERATED_BODY()

	float Throttle = 0.0f;
	float Steering = 0.0f;
	bool bHandbrake = false;
	float Seconds = 0.0f;

	/**
	 * When set, steering is chosen each frame like a keyboard player holding this band:
	 * -1, 0 or +1 only. Too deep (or past the deep band): counter-steer. Too shallow: steer into the slide. In band: neutral.
	 */
	EDSDriftBand HoldBand = EDSDriftBand::None;
};

/**
 * Development aid: plays a list of throttle / steering / handbrake steps into the vehicle movement,
 * holding several "keys" at once, so a drift can be tested without a person on the keyboard.
 * Added to the pawn at runtime by the development-only ds.Drive command. Zeroes every input when it ends.
 */
UCLASS(ClassGroup=(DriftSignal))
class DRIFTSIGNAL_API UDSScriptedInputComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDSScriptedInputComponent();

	void Play(const TArray<FDSScriptedInputStep>& InSteps);
	void Stop();
	bool IsPlaying() const { return Steps.IsValidIndex(StepIndex); }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UChaosVehicleMovementComponent* FindMovement() const;
	void Apply(float Throttle, float Steering, bool bHandbrake) const;
	float HoldSteering(EDSDriftBand Target) const;

	TArray<FDSScriptedInputStep> Steps;
	int32 StepIndex = INDEX_NONE;
	float StepTime = 0.0f;
};
