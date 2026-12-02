// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DSHUDDial.h"
#include "DSHUDSonar.h"
#include "DriftSignalPlayerController.h"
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

	/** Radio dial and sonar look (UDSHUDStyle). Missing asset: class defaults. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Corners")
	FSoftObjectPath StyleAsset = FSoftObjectPath(TEXT("/Game/DriftSignal/DA_HUD.DA_HUD"));

	/** Seconds the title screen takes to come up out of black when the level starts. 0: no fade. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Screen Fade", meta=(ClampMin="0.0"))
	float TitleFadeInSeconds = 1.5f;

	/** Seconds from black to the scene after TUNE IN. 0: no fade. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Screen Fade", meta=(ClampMin="0.0"))
	float DriveFadeInSeconds = 1.2f;

	/** Credits roll text, one entry per line. A line starting with '#' is a heading; an empty line is a gap. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Credits")
	TArray<FString> CreditsLines;

	/** Credits roll speed, in pixels per second at 1080 lines (scaled with the screen height). */
	UPROPERTY(Config, EditDefaultsOnly, Category="Credits", meta=(ClampMin="1.0"))
	float CreditsScrollSpeed = 45.0f;

	virtual void BeginPlay() override;
	virtual void DrawHUD() override;

private:

	/** Real time (unpaused) when the current fade from black started; negative when none runs. */
	float FadeStartedAt = -1.0f;
	float FadeSeconds = 0.0f;
	EDSMenuMode LastMenuMode = EDSMenuMode::Title;

	/** Real time when the credits roll started; negative while it is not shown. */
	float CreditsStartedAt = -1.0f;

	float LockMessageEndsAt = -1.0f;
	float DriftFlashEndsAt = -1.0f;
	float EndingShownAt = -1.0f;
	bool bSawLocked = false;
	bool bSawDrifting = false;
	bool bEndingDismissed = false;

	UPROPERTY(Transient)
	TObjectPtr<class UDSHUDStyle> Style;

	/** Bottom-right radio dial and bottom-left sonar. Plain helpers; their triangle lists persist between frames. */
	FDSHUDDial Dial;
	FDSHUDSonar Sonar;

	const class UDSHUDStyle& GetStyle() const;

	void DrawMenuOverlay(UFont* Font, class ADriftSignalPlayerController* Controller);
	void DrawCredits(UFont* Font, float RealNow);
	void TrackScreenFade(class ADriftSignalPlayerController* Controller, float RealNow);
	void DrawScreenFade(float RealNow);
	void DrawSignalTooWeak(UFont* Font, const class ADSSignalZone* Zone, const class UDSSignalSubsystem* Signals);
	void DrawLastTransmission(UFont* Font, class UDSSignalSubsystem* Signals, float Now);
};
