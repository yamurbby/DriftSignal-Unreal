// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DSRecoveryComponent.generated.h"

class ADSGrayboxBuilder;
class ADSVehiclePawn;
class UDSVehicleTuning;

/**
 * Puts the car back on the nearest road: after it has been flipped and slow for a while, after it falls into the sea
 * or off the map, or when the player presses the respawn key. Values come from the pawn's UDSVehicleTuning (Recovery).
 */
UCLASS(ClassGroup=(DriftSignal), meta=(BlueprintSpawnableComponent))
class UDSRecoveryComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UDSRecoveryComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Nearest road point, upright, facing along the road (the way closer to the car's heading), still, then a fade from black. */
	void RespawnNow(const TCHAR* Reason);

private:

	float FlippedSeconds = 0.0f;
	float FallenSeconds = 0.0f;
	float GraceSeconds = 0.0f;

	TWeakObjectPtr<ADSGrayboxBuilder> Builder;

	ADSVehiclePawn* GetVehicle() const;
	const UDSVehicleTuning& GetTuning() const;
	bool FindRespawn(const ADSVehiclePawn& Vehicle, FVector& OutLocation, FRotator& OutRotation);
};
