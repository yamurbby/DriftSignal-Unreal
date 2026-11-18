// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DSSignalZone.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;
class UAudioComponent;
class UDSProceduralRadio;
class UDSSignalData;
class UDSDriftComponent;
class ADSVehiclePawn;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDSSignalLockedSignature, FName, SignalId);

/**
 * A radio sitting in the world. While the player's car is inside the sphere, clarity follows the drift.
 * At full clarity the signal stays locked, the static stops, and the clear transmission plays.
 */
UCLASS()
class ADSSignalZone : public AActor
{
	GENERATED_BODY()

public:

	ADSSignalZone();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

	FName GetSignalId() const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal")
	TObjectPtr<UDSSignalData> SignalData;

	/** Trigger radius, centimetres. Placeholder 20 m. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal", meta=(ClampMin="100.0"))
	float Radius = 2000.0f;

	/** Beacon point light, candelas. The night look uses fixed exposure +3, so small numbers already read bright. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal|Look", meta=(ClampMin="0.0"))
	float BeaconLightCandelas = 250.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal|Look", meta=(ClampMin="1.0"))
	float BeaconLightRadiusMeters = 35.0f;

	/** Multiplies the beacon column glow. 1 is the old full-strength look. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal|Look", meta=(ClampMin="0.0"))
	float BeaconEmissiveScale = 0.45f;

	/** Multiplies the ground ring glow. The inner ring is a further 35% of this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal|Look", meta=(ClampMin="0.0"))
	float RingEmissiveScale = 0.35f;

	UPROPERTY(BlueprintAssignable, Category="Signal")
	FDSSignalLockedSignature OnSignalLocked;

	float GetClarity() const { return Clarity; }
	bool IsLocked() const { return bLocked; }

	/** Sets the lock flag, clarity, and beacon color. Does not write the save. */
	void SetLockedState(bool bNowLocked);

	/** Stops asset audio and the procedural radio. Safe to call while the game is paused. */
	void Silence();

	bool ContainsActor(const AActor* Actor) const;

private:

	UPROPERTY(VisibleAnywhere, Category="Signal")
	TObjectPtr<USphereComponent> Trigger;

	UPROPERTY(VisibleAnywhere, Category="Signal")
	TObjectPtr<UStaticMeshComponent> BeaconMesh;

	UPROPERTY(VisibleAnywhere, Category="Signal")
	TObjectPtr<UPointLightComponent> BeaconLight;

	UPROPERTY(VisibleAnywhere, Category="Signal")
	TObjectPtr<UInstancedStaticMeshComponent> BoundaryRing;

	UPROPERTY(VisibleAnywhere, Category="Signal")
	TObjectPtr<UInstancedStaticMeshComponent> InnerRing;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BoundaryMaterial;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> InnerMaterial;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BeaconMaterial;

	UPROPERTY(VisibleAnywhere, Category="Signal")
	TObjectPtr<UAudioComponent> StaticAudio;

	UPROPERTY(VisibleAnywhere, Category="Signal")
	TObjectPtr<UAudioComponent> ClearAudio;

	/** Used when the signal has no StaticSound and no ClearSound. */
	UPROPERTY(VisibleAnywhere, Category="Signal")
	TObjectPtr<UAudioComponent> RadioAudio;

	UPROPERTY()
	TObjectPtr<UDSProceduralRadio> Radio;

	bool UsesAssetAudio() const;

	float Clarity = 0.0f;
	bool bLocked = false;
	bool bWasSpinning = false;

	ADSVehiclePawn* FindPlayerInside() const;
	bool AllowsTransmission() const;
	void UpdateProceduralRadio(float DeltaSeconds);
	void RefreshBeacon();
	void PlaceBeaconOnRim();
	void BuildBoundaryRings();
	void AddRing(UInstancedStaticMeshComponent* Mesh, float RadiusCm, float RadialMeters, float GroundZ);
	void ApplyAudio();
	void DrawSignalDebug() const;
	void Lock();
};
