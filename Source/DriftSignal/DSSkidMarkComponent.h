// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DSSkidMarkComponent.generated.h"

class UDSDriftFXSettings;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;

/**
 * Lays dark rubber strips behind the rear wheels while the car drifts. One world-space instanced mesh per rear wheel,
 * flat strips (a thin engine cube) on the road contact point, used as a ring buffer: once MaxMarksPerWheel is reached the oldest strip
 * is moved to the newest spot. No collision, no shadow, one draw per wheel.
 */
UCLASS(ClassGroup=(DriftSignal), meta=(BlueprintSpawnableComponent))
class UDSSkidMarkComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UDSSkidMarkComponent();

	/** Empty: loads DefaultSettings at BeginPlay; missing asset: UDSDriftFXSettings class defaults. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drift FX")
	TObjectPtr<UDSDriftFXSettings> Settings;

	UPROPERTY(EditAnywhere, Category="Drift FX")
	FSoftObjectPath DefaultSettings = FSoftObjectPath(TEXT("/Game/DriftSignal/DA_DriftFX.DA_DriftFX"));

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:

	/** One per rear wheel, same order as WheelIndices. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Trails;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MarkMaterial;

	TArray<int32> WheelIndices;
	TArray<FVector> LastPoints;
	TArray<bool> HasLastPoint;
	TArray<int32> NextRecycled;

	const UDSDriftFXSettings& GetSettings() const;
	void CreateTrails();
	/** Returns true when an existing instance was moved (render state needs a refresh). */
	bool AddSegment(int32 TrailIndex, const FVector& From, const FVector& To);
};
