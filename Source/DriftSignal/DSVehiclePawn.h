// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DriftSignalSportsCar.h"
#include "DSVehiclePawn.generated.h"

class UPointLightComponent;
class URectLightComponent;

class UDSVehicleTuning;
class UDSDriftComponent;
class UDSDriftAssistComponent;
class UDSRecoveryComponent;
class UDSSkidMarkComponent;
class UDSTireSmokeComponent;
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

	/** Flip, sea, and respawn-key recovery onto the nearest road. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="DriftSignal")
	TObjectPtr<UDSRecoveryComponent> Recovery;

	/** Rubber strips behind the rear wheels while drifting (DA_DriftFX). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="DriftSignal")
	TObjectPtr<UDSSkidMarkComponent> SkidMarks;

	/** Smoke puffs from the rear wheels while drifting (DA_DriftFX, M_DS_Smoke). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="DriftSignal")
	TObjectPtr<UDSTireSmokeComponent> TireSmoke;

	/** The template reset key (Backspace) respawns on the nearest road instead of lifting the car in place. */
	virtual void DoResetVehicle() override;

protected:

	/** The template's timer flip check is replaced by UDSRecoveryComponent, which also handles a car on its side. */
	virtual void FlippedCheck() override {}

public:

	/** Weak shadowless light at the chase camera so the car never goes fully black at night.
	 *  Lighting channel 1 only: give the car's meshes channel 1 so it lights nothing else. Off (0) until the Blueprint sets it. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="DriftSignal")
	TObjectPtr<UPointLightComponent> CarFillLight;

	/** Blue underglow: a shadowless rect light under the body, facing the ground, the size of the car's footprint.
	 *  Static (owner, 2026-12-02: it does not react to signals). Color, intensity, size, and height are set on the Blueprint. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="DriftSignal")
	TObjectPtr<URectLightComponent> UnderglowLight;

private:

	void ApplyTuning();

	/** Last strength written to the wheels. Used so torque is not pushed every tick. */
	float AppliedHandbrakeStrength = -1.0f;
};
