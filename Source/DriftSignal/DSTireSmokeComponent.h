// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DSTireSmokeComponent.generated.h"

class UDSDriftFXSettings;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;

/**
 * Tire smoke while the car drifts: soft puffs leave the rear wheels, drift up, grow, and fade. A fixed pool of
 * camera-facing quads in one world-space instanced mesh (M_DS_Smoke); per-instance custom data 0 carries each puff's
 * fade. Each frame the pool is moved with one batch update, so instances are never added or removed after BeginPlay.
 */
UCLASS(ClassGroup=(DriftSignal), meta=(BlueprintSpawnableComponent))
class UDSTireSmokeComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UDSTireSmokeComponent();

	/** Empty: loads DefaultSettings at BeginPlay; missing asset: UDSDriftFXSettings class defaults. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift FX")
	TObjectPtr<UDSDriftFXSettings> Settings;

	UPROPERTY(EditAnywhere, Category="Drift FX")
	FSoftObjectPath DefaultSettings = FSoftObjectPath(TEXT("/Game/DriftSignal/DA_DriftFX.DA_DriftFX"));

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:

	struct FPuff
	{
		FVector Position = FVector::ZeroVector;
		FVector Velocity = FVector::ZeroVector;
		float Age = 0.0f;
		bool bAlive = false;
	};

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Puffs;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> SmokeMaterial;

	TArray<FPuff> Pool;
	TArray<FTransform> Transforms;
	TArray<int32> WheelIndices;
	TArray<float> SpawnCredit;
	int32 NextPuff = 0;
	bool bAnyAlive = false;
	FRandomStream Random;

	const UDSDriftFXSettings& GetSettings() const;
	void Spawn(const FVector& Position, const FVector& CarVelocity);
};
