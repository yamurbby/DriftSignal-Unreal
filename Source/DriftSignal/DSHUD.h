// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DSHUDDial.h"
#include "DSHUDSonar.h"
#include "DSHUDText.h"
#include "DSHUDCanvasBatch.h"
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

	/** Credits text (UDSCreditsData). Missing: the class defaults. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Credits")
	FSoftObjectPath CreditsAsset = FSoftObjectPath(TEXT("/Game/DriftSignal/DA_Credits.DA_Credits"));

	/** Credits roll speed, in pixels per second at 1080 lines (scaled with the screen height). */
	UPROPERTY(Config, EditDefaultsOnly, Category="Credits", meta=(ClampMin="1.0"))
	float CreditsScrollSpeed = 40.0f;

	/** Seconds the credits stand still in their designed place before they start to roll. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Credits", meta=(ClampMin="0.0"))
	float CreditsHoldSeconds = 4.0f;

	/** Small headings above each credit. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Credits")
	FLinearColor CreditsHeadingColor = FLinearColor(0.17f, 0.32f, 0.78f, 1.0f);

	/** "Thanks for listening." and its glow. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Credits")
	FLinearColor CreditsClosingColor = FLinearColor(0.55f, 0.72f, 1.0f, 1.0f);

	// Menu screens (title, frequencies, later ending and credits). Fonts change here only.

	/** Logo, big numbers, headings (DS_Display: Exo 2 Regular, Bold, BlackItalic). A UFont asset. Empty: engine Roboto. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Menu Look")
	FSoftObjectPath DisplayFont;

	/** Menu lines, tagline, messages, credits text. A UFont asset. Empty: engine Roboto. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Menu Look")
	FSoftObjectPath BodyFont;

	/** Small labels and key hints (DS_Mono: Share Tech Mono). A UFont asset. Empty: engine Roboto. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Menu Look")
	FSoftObjectPath MonoFont;

	/** Typeface names inside those fonts, one per text style. Ignored for a slot whose font is empty (Roboto names are used). */
	UPROPERTY(Config, EditDefaultsOnly, Category="Menu Look")
	FName LogoTypeface;

	UPROPERTY(Config, EditDefaultsOnly, Category="Menu Look")
	FName HeavyTypeface;

	UPROPERTY(Config, EditDefaultsOnly, Category="Menu Look")
	FName BodyTypeface;

	/** Empty: BodyTypeface. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Menu Look")
	FName BodyLightTypeface;

	UPROPERTY(Config, EditDefaultsOnly, Category="Menu Look")
	FName MonoTypeface;

	/** Accent only: the logo's slashes, the selection arrow, ENTER in hints, the last signal bar. Linear color; (1, 0.12, 0.01) is a more vivid orange. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Menu Look")
	FLinearColor MenuAccentColor = FLinearColor(1.0f, 0.36f, 0.08f, 1.0f);

	/** Selected menu line and logo letters. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Menu Look")
	FLinearColor MenuTextColor = FLinearColor(0.96f, 0.94f, 1.0f, 1.0f);

	/** Unselected lines, tagline, small labels. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Menu Look")
	FLinearColor MenuMutedColor = FLinearColor(0.62f, 0.60f, 0.78f, 0.9f);

	/** Dark purple shade behind the title text, fading out toward the screen's middle. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Menu Look")
	FLinearColor MenuShadeColor = FLinearColor(0.025f, 0.012f, 0.07f, 0.8f);

	/** Frame line and wave line on the title. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Menu Look")
	FLinearColor MenuLineColor = FLinearColor(0.45f, 0.55f, 1.0f, 0.5f);

	/** Small line above the logo. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Menu Look")
	FString TitleRadioLine = TEXT("98.7 MHz — STATIC");

	/** Final screen lines. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Ending")
	FString EndingLockedLine = TEXT("LAST TRANSMISSION — LOCKED");

	UPROPERTY(Config, EditDefaultsOnly, Category="Ending")
	FString EndingQuietLine = TEXT("All signals locked. The city is quiet now.");

	/** How dark the scene gets behind the ending screens, 0..1. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Ending", meta=(ClampMin="0.0", ClampMax="1.0"))
	float EndingDarken = 0.62f;

	/** Background blur through depth of field: aperture (lower = stronger) and sensor width (larger = stronger). Off on Low quality, which has no depth of field. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Ending", meta=(ClampMin="1.0"))
	float EndingBlurFstop = 1.0f;

	UPROPERTY(Config, EditDefaultsOnly, Category="Ending", meta=(ClampMin="1.0"))
	float EndingBlurSensorWidthMm = 120.0f;

	/** Seconds for the scene to blur and darken (and to clear again). */
	UPROPERTY(Config, EditDefaultsOnly, Category="Ending", meta=(ClampMin="0.05"))
	float EndingBlurSeconds = 1.5f;

	/** Edge darkening behind the ending screens, 0..1 at the edges. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Ending", meta=(ClampMin="0.0", ClampMax="1.0"))
	float EndingVignette = 0.0f;

	/** Thin wave on the final screen: electric blue. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Ending")
	FLinearColor EndingWaveColor = FLinearColor(0.08f, 0.45f, 1.0f, 1.0f);

	/** Seconds between signal bars lighting up on the 5/5 screen. */
	UPROPERTY(Config, EditDefaultsOnly, Category="Ending", meta=(ClampMin="0.0"))
	float EndingBarStepSeconds = 0.55f;

	ADSHUD();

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
	bool bSawLocked = false;
	bool bSawDrifting = false;

	UPROPERTY(Transient)
	TObjectPtr<class UDSHUDStyle> Style;

	/** Bottom-right radio dial and bottom-left sonar. Plain helpers; their triangle lists persist between frames. */
	FDSHUDDial Dial;
	FDSHUDSonar Sonar;

	const class UDSHUDStyle& GetStyle() const;

	void DrawMenuOverlay(UFont* Font, class ADriftSignalPlayerController* Controller);

	/** Title and frequencies screen (DSHUDTitle.cpp). */
	void DrawTitleScreen(class ADriftSignalPlayerController* Controller, float RealNow);
	/** Logo: DRIFT, accent slashes with a short flicker, SIGNAL. Returns the drawn height. */
	float DrawLogo(float X, float Y, float SizePx, float RealNow, float Alpha = 1.0f);
	/** A sine line from X0 to X1 that calms to flat from CalmFrom (0..1 along it) and fades out from FadeFrom. */
	void DrawWaveLine(float X0, float X1, float Y, float Amplitude, float Wavelength, float RealNow, const FLinearColor& Color, float Thickness, float CalmFrom, float FadeFrom, float FadeInTo = 0.0f);
	/** Up/down arrows, SELECT, accent ENTER, CONFIRM (or the given words). */
	void DrawKeyHint(float X, float Y, const TCHAR* Action, const TCHAR* KeyWord, const TCHAR* KeyAction, bool bArrows);

	FDSHUDText MenuText;
	FDSHUDCanvasBatch MenuBatch;
	/** Two-column credits over the ending backdrop (DSHUDCredits.cpp). Rolls up after a hold; when it has left the screen, the controller returns to the title. */
	void DrawCredits(class ADriftSignalPlayerController* Controller, float RealNow);
	/** DrawLogo centred on the screen at Y. Returns the drawn height. */
	float DrawLogoCentered(float Y, float SizePx, float RealNow, float Alpha);

	UPROPERTY(Transient)
	TObjectPtr<class UDSCreditsData> Credits;
	void TrackScreenFade(class ADriftSignalPlayerController* Controller, float RealNow);
	void DrawScreenFade(float RealNow);
	void DrawSignalTooWeak(UFont* Font, const class ADSSignalZone* Zone, const class UDSSignalSubsystem* Signals);
	/** Ending screens (DSHUDEnding.cpp): blurred, darkened scene, then the message or the 5/5 screen. */
	void DrawEndingScreen(class ADriftSignalPlayerController* Controller, float RealNow);
	void DrawEndingMessage(class ADriftSignalPlayerController* Controller, float Elapsed);
	void DrawEndingSummary(float Elapsed, float RealNow, float HintAt);
	/** The one backdrop of every ending screen: depth-of-field blur, dark purple layer, vignette. Returns 0..1 how far it has come in. */
	float DrawEndingBackdrop(bool bOn);
	/** Sets the blur and returns 0..1 how far the background has gone (blurred and dark). */
	float UpdateBackgroundBlur(bool bOn);

	/** Depth-of-field blur behind the ending and credits; weight 0 while playing. */
	UPROPERTY(VisibleAnywhere, Category="Ending")
	TObjectPtr<class UPostProcessComponent> BlurVolume;

	float BlurAmount = 0.0f;
	float LastBlurUpdate = -1.0f;
};
