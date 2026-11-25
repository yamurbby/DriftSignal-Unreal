// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DSHUD.generated.h"

/**
 * Canvas radio HUD. No widget asset. Bands stay up while driving.
 * A signal zone adds the required-band outline, the waveform, and the name.
 */
UCLASS(Config=Game)
class ADSHUD : public AHUD
{
	GENERATED_BODY()

public:

	// Radio panel look. Values come from [/Script/DriftSignal.DSHUD] in DefaultGame.ini.

	UPROPERTY(Config, EditDefaultsOnly, Category="Radio Panel")
	float PanelWidth = 420.0f;

	UPROPERTY(Config, EditDefaultsOnly, Category="Radio Panel")
	float PanelHeight = 96.0f;

	UPROPERTY(Config, EditDefaultsOnly, Category="Radio Panel")
	float PanelBottomMargin = 24.0f;

	/** Panel fill. Alpha is its transparency. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Radio Panel")
	FLinearColor PanelColor = FLinearColor(0.01f, 0.025f, 0.07f, 0.55f);

	/** Text and band colors. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Radio Panel")
	FLinearColor AccentColor = FLinearColor(0.20f, 0.62f, 1.0f, 1.0f);

	/** Signal color on the HUD: required-band mark, frequencies, SIGNAL LOCKED, title. Matches the unlocked signal color in DA_SignalScan. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Radio Panel")
	FLinearColor SignalColor = FLinearColor(0.72f, 0.86f, 1.0f, 1.0f);

	/** SPIN warning text. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Radio Panel")
	FLinearColor WarningColor = FLinearColor(1.0f, 0.45f, 0.58f, 1.0f);

	/** Panel opacity outside a signal zone, 0..1. 0 hides the panel there. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Radio Panel", meta=(ClampMin="0.0", ClampMax="1.0"))
	float PanelOutsideZoneOpacity = 0.0f;

	// Speed, top right

	UPROPERTY(Config, EditDefaultsOnly, Category="Speed")
	bool bShowSpeed = true;

	/** The bar under the number is full at this speed. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Speed", meta=(ClampMin="10.0"))
	float SpeedBarMaxKmh = 200.0f;

	UPROPERTY(Config, EditDefaultsOnly, Category="Speed", meta=(ClampMin="10.0"))
	float SpeedBarWidth = 160.0f;

	/** Size of the speed number (engine large font). */
	UPROPERTY(Config, EditDefaultsOnly, Category="Speed", meta=(ClampMin="0.5"))
	float SpeedTextScale = 3.0f;

	// Minimap, bottom left (DSHUDMinimap)

	UPROPERTY(Config, EditDefaultsOnly, Category="Minimap")
	bool bShowMinimap = true;

	/** Longest side of the map, pixels. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Minimap", meta=(ClampMin="60.0"))
	float MinimapSize = 260.0f;

	UPROPERTY(Config, EditDefaultsOnly, Category="Minimap", meta=(ClampMin="0.0"))
	float MinimapMargin = 24.0f;

	/** Turns the map. 180 puts the sea at the bottom. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Minimap")
	float MinimapRotationDegrees = 180.0f;

	/** Roads and buildings on the map. Signals use SignalColor (open) and AccentColor (locked). */
	UPROPERTY(Config, EditDefaultsOnly, Category="Minimap")
	FLinearColor MinimapRoadColor = FLinearColor(0.45f, 0.52f, 0.72f, 0.40f);

	UPROPERTY(Config, EditDefaultsOnly, Category="Minimap")
	FLinearColor MinimapBuildingColor = FLinearColor(0.30f, 0.38f, 0.60f, 0.35f);

	virtual void DrawHUD() override;

private:

	float LockMessageEndsAt = -1.0f;
	float DriftFlashEndsAt = -1.0f;
	float EndingShownAt = -1.0f;
	bool bSawLocked = false;
	bool bSawDrifting = false;
	bool bEndingDismissed = false;

	void DrawMenuOverlay(UFont* Font, class ADriftSignalPlayerController* Controller);
	/** Returns the y below the speed block, where the frequency count goes. */
	float DrawSpeed(UFont* Font);
	void DrawFrequencyCount(UFont* Font, const class UDSSignalSubsystem* Signals, float Y);
	void DrawSignalTooWeak(UFont* Font, const class ADSSignalZone* Zone, const class UDSSignalSubsystem* Signals);
	void DrawLastTransmission(UFont* Font, class UDSSignalSubsystem* Signals, float Now);
};
