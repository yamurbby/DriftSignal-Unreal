// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DSHUDStyle.generated.h"

/**
 * Look and layout of the driving HUD corners: the radio dial (bottom right) and the sonar map (bottom left).
 * Pixel values are for a 1080 px tall screen and scale with the screen height. ADSHUD loads DA_HUD
 * (StyleAsset in DefaultGame.ini); without it the class defaults below are used.
 */
UCLASS(BlueprintType)
class UDSHUDStyle : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:

	// Layout and colors

	/** Screen height the pixel values are written for. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Layout", meta=(ClampMin="240.0"))
	float ReferenceHeight = 1080.0f;

	/** Gap from the screen edges, pixels at ReferenceHeight. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Layout", meta=(ClampMin="0.0"))
	float SafeMargin = 36.0f;

	/** Dark navy, semi-transparent ground behind the dial and inside the sonar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Colors")
	FLinearColor PanelColor = FLinearColor(0.010f, 0.022f, 0.065f, 0.62f);

	/** Main color: the signal whitish blue. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Colors")
	FLinearColor PrimaryColor = FLinearColor(0.72f, 0.86f, 1.0f, 1.0f);

	/** Secondary color: pale blue for tracks, frames, roads. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Colors")
	FLinearColor SecondaryColor = FLinearColor(0.36f, 0.50f, 0.80f, 0.55f);

	/** Locked signals on the sonar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Colors")
	FLinearColor LockedColor = FLinearColor(0.20f, 0.62f, 1.0f, 1.0f);

	/** Numbers and the car arrow. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Colors")
	FLinearColor TextColor = FLinearColor(1.0f, 1.0f, 1.0f, 1.0f);

	/** Alpha multiplier for the last transmission while it is still too weak. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Colors", meta=(ClampMin="0.0", ClampMax="1.0"))
	float WeakSignalAlpha = 0.3f;

	// Radio dial, bottom right

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dial")
	bool bShowDial = true;

	/** Arc radius, pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dial", meta=(ClampMin="20.0"))
	float DialRadius = 96.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dial", meta=(ClampMin="1.0"))
	float DialThickness = 7.0f;

	/** Alpha of the empty part of the arc, on SecondaryColor, so the speed fill stands out. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dial", meta=(ClampMin="0.0", ClampMax="1.0"))
	float DialTrackAlpha = 0.35f;

	/** The arc is full at this speed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dial", meta=(ClampMin="10.0"))
	float DialMaxKmh = 200.0f;

	/** One notch every this many km/h. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dial", meta=(ClampMin="5.0"))
	float DialTickStepKmh = 20.0f;

	/** Every Nth notch is long. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dial", meta=(ClampMin="1"))
	int32 DialMajorTickEvery = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dial", meta=(ClampMin="1.0"))
	float DialTickLength = 9.0f;

	/** Inner padding of the panel behind the dial. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dial", meta=(ClampMin="0.0"))
	float DialPadding = 16.0f;

	/** Speed number, engine large font. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dial", meta=(ClampMin="0.2"))
	float SpeedTextScale = 2.2f;

	/** "KM/H", band labels and the n/5 count, engine small font. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dial", meta=(ClampMin="0.2"))
	float SmallTextScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dial", meta=(ClampMin="10.0"))
	float BandBoxWidth = 62.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dial", meta=(ClampMin="6.0"))
	float BandBoxHeight = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dial", meta=(ClampMin="0.0"))
	float BandBoxGap = 8.0f;

	/** Gap between the arc's flat side and the band boxes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dial", meta=(ClampMin="0.0"))
	float BandRowGap = 14.0f;

	/** Signal count dots above the arc. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dial", meta=(ClampMin="1.0"))
	float CountDotRadius = 4.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dial", meta=(ClampMin="2.0"))
	float CountDotSpacing = 15.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dial", meta=(ClampMin="0.0"))
	float CountRowGap = 14.0f;

	/** The matched band box pulses this many times per second. 0 keeps it steady. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dial", meta=(ClampMin="0.0"))
	float MatchPulseHz = 2.0f;

	// Sonar map, bottom left

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sonar")
	bool bShowSonar = true;

	/** Map radius on screen, pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sonar", meta=(ClampMin="30.0"))
	float SonarRadius = 120.0f;

	/** World distance from the car to the map rim, meters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sonar", meta=(ClampMin="20.0"))
	float SonarRangeMeters = 250.0f;

	/** One sweep turn takes this long. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sonar", meta=(ClampMin="0.2"))
	float SweepSeconds = 3.0f;

	/** Angle of the fading tail behind the sweep line. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sonar", meta=(ClampMin="2.0", ClampMax="180.0"))
	float SweepWidthDegrees = 45.0f;

	/** Opacity at the sweep's leading edge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sonar", meta=(ClampMin="0.0", ClampMax="1.0"))
	float SweepAlpha = 0.3f;

	/** One ping ring around an open signal grows and fades over this time. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sonar", meta=(ClampMin="0.2"))
	float PingSeconds = 2.2f;

	/** How far a ping ring grows past the dot, pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sonar", meta=(ClampMin="1.0"))
	float PingGrowPixels = 16.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sonar", meta=(ClampMin="1.0"))
	float SignalDotSize = 7.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sonar", meta=(ClampMin="2.0"))
	float CarArrowSize = 11.0f;

	/** Arrows on the rim for signals out of range. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sonar", meta=(ClampMin="2.0"))
	float EdgeArrowSize = 7.0f;

	/** Road line width as a share of the road's true width on the map, with RoadMinThickness as the floor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sonar", meta=(ClampMin="0.0"))
	float RoadWidthShare = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sonar", meta=(ClampMin="0.5"))
	float RoadMinThickness = 1.5f;

	/** Building fill alpha, on SecondaryColor. Edges use SecondaryColor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sonar", meta=(ClampMin="0.0", ClampMax="1.0"))
	float BuildingFillAlpha = 0.25f;

	/** Nearest open signal name and distance, right of the map. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sonar", meta=(ClampMin="0.2"))
	float LabelTextScale = 1.1f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sonar", meta=(ClampMin="0.0"))
	float LabelGap = 16.0f;
};
