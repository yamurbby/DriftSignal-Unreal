// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DriftSignalSportsCar.h"
#include "DSVehiclePawn.generated.h"

class UDSVehicleTuning;
class UChaosWheeledVehicleMovementComponent;

/**
 * Gameplay vehicle. Subclasses ADriftSignalSportsCar so the sports-car constructor
 * (wheels, engine, transmission, steering, chassis) still runs. BP_SportsCar_Pawn's
 * native parent is that class. While a tuning asset is set, keyboard steering and
 * handbrake follow that asset instead of the movement component's default input rates.
 */
UCLASS(Blueprintable)
class ADSVehiclePawn : public ADriftSignalSportsCar
{
	GENERATED_BODY()

public:

	ADSVehiclePawn();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Data asset for steering ramp, handbrake, and (later) drift bands. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="DriftSignal")
	TObjectPtr<UDSVehicleTuning> Tuning;

private:

	void ApplyTuning();

	/** Last strength written to the wheels. Used so torque is not pushed every tick. */
	float AppliedHandbrakeStrength = -1.0f;
};
