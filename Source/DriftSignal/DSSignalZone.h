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
class UDSSignalScanSettings;
class UDSDriftComponent;
class ADSVehiclePawn;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDSSignalLockedSignature, FName, SignalId);

/**
 * A radio sitting in the world. From afar only a short antenna with a blinking lamp shows where it is.
 * Inside the sphere the static plays; the player scans (BeginScan) to reveal the boundary, the zone lights,
 * and the target band. Only a scanned zone gains clarity from the drift. At full clarity the signal locks,
 * the static stops, the clear transmission plays, and the zone stays lit in the locked color.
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

	/** Antenna, reveal timing, colors, zone lights, and the scan prompt. Empty uses UDSSignalScanSettings class defaults. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal")
	TObjectPtr<UDSSignalScanSettings> ScanSettings;

	/** Trigger radius, centimetres. Placeholder 20 m. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal", meta=(ClampMin="100.0"))
	float Radius = 2000.0f;

	/** Look only: column and dashed ring, no trigger, no audio, not registered (not counted in n/5). The title stage uses one. Set before BeginPlay. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Signal")
	bool bDisplayOnly = false;

	UPROPERTY(BlueprintAssignable, Category="Signal")
	FDSSignalLockedSignature OnSignalLocked;

	float GetClarity() const { return Clarity; }
	bool IsLocked() const { return bLocked; }
	bool IsScanned() const { return bScanned; }

	/** 0 before a scan, rising to 1 over RevealSeconds after it. */
	float GetRevealAlpha() const { return RevealAlpha; }

	/** Starts the reveal if the player's car is inside, the zone is not scanned yet, and the signal is not too weak. Returns true when it started. */
	bool BeginScan();

	FText GetScanPrompt() const;

	/** True for an unlocked last transmission while other signals are still open: no scan, no clarity. */
	bool IsSignalTooWeak() const;

	/** The weak-signal line with the number of signals still open filled in. */
	FText GetWeakSignalPrompt() const;

	/** Sets the lock flag, clarity, and look. Locked zones count as scanned and stay lit. Does not write the save. */
	void SetLockedState(bool bNowLocked);

	/** Stops asset audio and the procedural radio. Safe to call while the game is paused. Leaves a lock fragment playing. */
	void Silence();

	/** True while this signal's lock fragment (SignalData->LockFragment) is playing. */
	bool IsFragmentPlaying() const;

	bool ContainsActor(const AActor* Actor) const;

private:

	UPROPERTY(VisibleAnywhere, Category="Signal")
	TObjectPtr<USphereComponent> Trigger;

	UPROPERTY(VisibleAnywhere, Category="Signal")
	TObjectPtr<UStaticMeshComponent> AntennaPole;

	UPROPERTY(VisibleAnywhere, Category="Signal")
	TObjectPtr<UStaticMeshComponent> AntennaLamp;

	UPROPERTY(VisibleAnywhere, Category="Signal")
	TObjectPtr<UPointLightComponent> AntennaLight;

	UPROPERTY(VisibleAnywhere, Category="Signal")
	TObjectPtr<UInstancedStaticMeshComponent> BoundaryRing;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> ZoneLights;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BoundaryMaterial;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> LampMaterial;

	/** Glow material on the pole in column mode. */
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> PoleMaterial;

	UPROPERTY(VisibleAnywhere, Category="Signal")
	TObjectPtr<UAudioComponent> StaticAudio;

	UPROPERTY(VisibleAnywhere, Category="Signal")
	TObjectPtr<UAudioComponent> ClearAudio;

	/** Used when the signal has no StaticSound and no ClearSound. */
	UPROPERTY(VisibleAnywhere, Category="Signal")
	TObjectPtr<UAudioComponent> RadioAudio;

	/** Plays SignalData->LockFragment once on a new lock. Not spatialized, radio filter from the scan settings. */
	UPROPERTY(VisibleAnywhere, Category="Signal")
	TObjectPtr<UAudioComponent> FragmentAudio;

	UPROPERTY()
	TObjectPtr<UDSProceduralRadio> Radio;

	void PlayLockFragment();

	bool UsesAssetAudio() const;

	float Clarity = 0.0f;
	bool bLocked = false;
	bool bWasSpinning = false;
	bool bScanned = false;
	float RevealAlpha = 0.0f;
	float BlinkClock = 0.0f;
	float GroundZ = 15.0f;

	/** Every boundary segment, placed in order around the circle; the reveal adds them one by one. */
	TArray<FTransform> BoundarySegments;
	int32 ShownSegments = 0;

	const UDSSignalScanSettings& Settings() const;
	ADSVehiclePawn* FindPlayerInside() const;
	bool AllowsTransmission() const;
	void UpdateProceduralRadio(float DeltaSeconds);
	void FindGround();
	void BuildAntenna();
	void BuildBoundary();
	/** Dim dashed ring shown before the scan. BeginScan clears it and the solid ring sweeps in. */
	void ShowPreScanRing();
	void BuildZoneLights();
	void UpdateAntenna(float DeltaSeconds);
	void UpdateReveal(float DeltaSeconds);
	void ApplyRevealLook();
	FLinearColor ZoneColor() const;
	void ApplyAudio();
	void DrawSignalDebug() const;

public:

	/** A new lock: fragment, look, broadcast, save. The clarity step calls it at 100%; dev builds also through ds.Lock. */
	void Lock();
};
