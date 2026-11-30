// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DSSignalScanSettings.generated.h"

/**
 * How every signal zone looks and reveals itself. One asset shared by all zones; a zone without one uses the class defaults.
 * Far away: a short antenna with a blinking lamp. Inside, before a scan: static and a prompt only.
 * After the scan key: the ground boundary sweeps in, the zone lights come on one by one, the band shows on the HUD.
 * Signals are whitish blue (SignalColor). Locked zones turn electric blue (LockedColor) and stay lit.
 * Also holds how the lock fragment sounds (volume and radio filter), shared by every zone.
 */
UCLASS(BlueprintType)
class UDSSignalScanSettings : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:

	// Antenna (seen from afar)

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Antenna", meta=(ClampMin="0.5"))
	float AntennaHeightMeters = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Antenna", meta=(ClampMin="0.02"))
	float AntennaPoleWidthMeters = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Antenna", meta=(ClampMin="0.05"))
	float AntennaLampSizeMeters = 0.4f;

	/** Meters in from the boundary, toward the center, where the antenna stands. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Antenna", meta=(ClampMin="0.0"))
	float AntennaInsetMeters = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Antenna", meta=(ClampMin="0.1"))
	float BlinkPeriodSeconds = 1.4f;

	/** Share of each blink period the lamp is on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Antenna", meta=(ClampMin="0.05", ClampMax="1.0"))
	float BlinkOnFraction = 0.35f;

	/** Emissive brightness of the lamp while on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Antenna", meta=(ClampMin="0.0"))
	float AntennaLampEmissive = 1.2f;

	/**
	 * Column mode: the pole itself glows in the zone color (a tall light column, AntennaHeightMeters by AntennaPoleWidthMeters),
	 * the lamp cube is hidden, and the point light sits near the ground at ColumnLightHeightMeters. Off: the short antenna with a lamp.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Antenna")
	bool bColumnMode = true;

	/** Column mode: the column stands at the zone center, so heading for it puts the drift in the middle of the zone
	 *  (owner playtest 2026-11-30). Off: just inside the rim, AntennaInsetMeters in. It has no collision. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Antenna", meta=(EditCondition="bColumnMode"))
	bool bColumnAtCenter = true;

	/** Column mode: a locked signal's column switches off; only its blue ground ring stays. Open signals stay easy to spot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Antenna", meta=(EditCondition="bColumnMode"))
	bool bHideColumnWhenLocked = true;

	/** Emissive brightness of the glowing column (column mode). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Antenna", meta=(ClampMin="0.0", EditCondition="bColumnMode"))
	float ColumnEmissive = 0.4f;

	/** Height of the point light in column mode, so it lights the ground around the column foot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Antenna", meta=(ClampMin="0.0", EditCondition="bColumnMode"))
	float ColumnLightHeightMeters = 0.8f;

	/** Lamp glow while the blink is off, as a share of the on glow, so the antenna never vanishes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Antenna", meta=(ClampMin="0.0", ClampMax="1.0"))
	float AntennaLampOffShare = 0.25f;

	/** Small shadowless point light at the lamp while it is on. 0 keeps it emissive only. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Antenna", meta=(ClampMin="0.0"))
	float AntennaLightCandelas = 40.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Antenna", meta=(ClampMin="1.0"))
	float AntennaLightRadiusMeters = 12.0f;

	// Scan reveal

	/** Seconds from the scan key until the boundary and all zone lights are fully on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Reveal", meta=(ClampMin="0.1"))
	float RevealSeconds = 2.5f;

	/** Boundary segment width across the circle, meters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Reveal", meta=(ClampMin="0.1"))
	float BoundaryWidthMeters = 0.6f;

	/** Boundary glow at full reveal. Kept low so it reads soft on the wet ground. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Reveal", meta=(ClampMin="0.0"))
	float BoundaryEmissive = 0.12f;

	/** Before the scan the boundary shows as a dim dashed ring, so the zone is readable: glow as a share of BoundaryEmissive. 0 hides it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Reveal", meta=(ClampMin="0.0", ClampMax="1.0"))
	float BoundaryPreScanShare = 0.45f;

	/** Dashed pre-scan ring: one segment shown out of this many. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Reveal", meta=(ClampMin="1", ClampMax="8"))
	int32 BoundaryPreScanDashEvery = 2;

	/** Lights that come on one by one around the zone during the reveal. Each is a shadowless point light. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Reveal", meta=(ClampMin="0", ClampMax="6"))
	int32 ZoneLightCount = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Reveal", meta=(ClampMin="0.0"))
	float ZoneLightCandelas = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Reveal", meta=(ClampMin="1.0"))
	float ZoneLightRadiusMeters = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Reveal", meta=(ClampMin="0.5"))
	float ZoneLightHeightMeters = 5.0f;

	/** Zone lights switch off when the camera is farther than this, so locked zones far away cost nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Reveal", meta=(ClampMin="10.0"))
	float ZoneLightCullMeters = 150.0f;

	// Colors

	/** Signal orange: antenna lamp and the boundary of an unlocked zone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Colors")
	FLinearColor SignalColor = FLinearColor(1.0f, 0.42f, 0.08f);

	/** Boundary and antenna once the signal is locked. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Colors")
	FLinearColor LockedColor = FLinearColor(0.20f, 0.62f, 1.0f);

	/** Zone lights. City blue-white, not orange. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Colors")
	FLinearColor ZoneLightColor = FLinearColor(0.50f, 0.66f, 1.0f);

	// Lock fragment (the voice or music line a signal plays once when it locks)

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio", meta=(ClampMin="0.0"))
	float FragmentVolume = 1.0f;

	/** Radio sound on the fragment: frequencies below this are cut. 0 turns the cut off. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio", meta=(ClampMin="0.0"))
	float FragmentHighPassHz = 250.0f;

	/** Radio sound on the fragment: frequencies above this are cut. 0 turns the cut off. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio", meta=(ClampMin="0.0"))
	float FragmentLowPassHz = 4500.0f;

	// HUD

	/** Entering a zone scans it at once: the boundary, lights and band appear without pressing E. Off: the player presses E (ScanPrompt). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Reveal")
	bool bAutoScanOnEnter = true;

	/** Shown inside a zone that has not been scanned yet (only when auto scan is off). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="HUD")
	FText ScanPrompt = NSLOCTEXT("DriftSignal", "ScanPrompt", "E  —  SCAN");

	/** Shown inside the last transmission while other signals are still open. {Left} is how many. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="HUD")
	FText WeakSignalPrompt = NSLOCTEXT("DriftSignal", "WeakSignalPrompt", "SIGNAL TOO WEAK  —  LOCK {Left} MORE");
};
