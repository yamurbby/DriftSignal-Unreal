// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"

class UCanvas;
class UObject;

/** Which slot and weight a line uses. Logo and Heavy use the display font; Body and Light the body font. */
enum class EDSTextStyle : uint8
{
	Logo,	// display font, its typeface (fallback Roboto Bold)
	Heavy,	// display font, upright (fallback Roboto Bold)
	Body,	// body font (fallback Roboto Regular)
	Light,	// body font, light typeface (fallback Roboto Light)
	Mono	// mono font: small labels and key hints (fallback Roboto Regular)
};

/** Where each style's font comes from: three font assets and a typeface name per style. One place for all menu fonts. */
struct FDSHUDFontSetup
{
	FSoftObjectPath DisplayFont;
	FSoftObjectPath BodyFont;
	FSoftObjectPath MonoFont;
	FName LogoTypeface;
	FName HeavyTypeface;
	FName BodyTypeface;
	FName LightTypeface;
	FName MonoTypeface;
};

/**
 * Screen text for the menu screens: two font slots (display and body) loaded from soft paths, sized in pixels
 * at 1080 lines, drawn on the canvas through Slate font info so large sizes stay sharp.
 * An empty or missing path falls back to the engine Roboto composite font.
 */
struct FDSHUDText
{
	/** Loads both slots. Call once (BeginPlay). */
	void Load(const FDSHUDFontSetup& Setup);

	/** Font info for one slot. SizePx is at 1080 lines; Scale is the canvas scale (height / 1080). */
	FSlateFontInfo Make(bool bDisplay, float SizePx, float Scale, int32 LetterSpacing = 0) const;
	FSlateFontInfo Make(EDSTextStyle Style, float SizePx, float Scale, int32 LetterSpacing = 0) const;

	FVector2D Measure(const FString& Text, const FSlateFontInfo& Font) const;

	/** Draws at the top-left corner X, Y. Returns the drawn size. */
	FVector2D Draw(UCanvas* Canvas, const FString& Text, const FSlateFontInfo& Font, float X, float Y, const FLinearColor& Color) const;

private:

	TWeakObjectPtr<const UObject> DisplayFont;
	TWeakObjectPtr<const UObject> BodyFont;
	TWeakObjectPtr<const UObject> MonoFont;
	FName MonoTypefaceName;
	FName DisplayTypefaceName;
	FName HeavyTypefaceName;
	FName BodyTypefaceName;
	FName LightTypefaceName;
};
