// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DriftSignalSportsCar.h"
#include "DSVehiclePawn.generated.h"

class UDSVehicleTuning;
class UDSDriftComponent;
class UDSDriftAssistComponent;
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

	/** Data asset for steering ramp, handbrake, and drift detection. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="DriftSignal")
	TObjectPtr<UDSVehicleTuning> Tuning;

	/** Slip angle, drift flag, and band. Created in the constructor. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="DriftSignal")
	TObjectPtr<UDSDriftComponent> Drift;

	/** Yaw damping and counter-steer while drifting. Created in the constructor. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="DriftSignal")
	TObjectPtr<UDSDriftAssistComponent> DriftAssist;

private:

	void ApplyTuning();

	/** Last strength written to the wheels. Used so torque is not pushed every tick. */
	float AppliedHandbrakeStrength = -1.0f;
};
