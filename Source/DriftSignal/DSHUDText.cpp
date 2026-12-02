// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSHUDText.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"

namespace DSHUDTextDefaults
{
	// Engine composite font with Regular, Bold, Italic, BoldItalic, Light typefaces.
	const TCHAR* EngineFont = TEXT("/Engine/EngineFonts/Roboto.Roboto");
}

void FDSHUDText::Load(const FDSHUDFontSetup& Setup)
{
	const UObject* Fallback = FSoftObjectPath(DSHUDTextDefaults::EngineFont).TryLoad();
	const UObject* Display = Setup.DisplayFont.IsNull() ? nullptr : Setup.DisplayFont.TryLoad();
	const UObject* Body = Setup.BodyFont.IsNull() ? nullptr : Setup.BodyFont.TryLoad();
	const UObject* Mono = Setup.MonoFont.IsNull() ? nullptr : Setup.MonoFont.TryLoad();
	DisplayFont = Display != nullptr ? Display : Fallback;
	BodyFont = Body != nullptr ? Body : Fallback;
	MonoFont = Mono != nullptr ? Mono : Fallback;
	// A typeface name only applies to the font it was written for. Roboto's typefaces are "Regular", "Bold",
	// "Italic", "Bold Italic", "Light"; an unknown name falls back to the first typeface.
	DisplayTypefaceName = Display != nullptr ? Setup.LogoTypeface : FName(TEXT("Bold"));
	HeavyTypefaceName = Display != nullptr ? Setup.HeavyTypeface : FName(TEXT("Bold"));
	BodyTypefaceName = Body != nullptr ? Setup.BodyTypeface : FName(TEXT("Regular"));
	LightTypefaceName = Body != nullptr ? (Setup.LightTypeface.IsNone() ? Setup.BodyTypeface : Setup.LightTypeface) : FName(TEXT("Light"));
	MonoTypefaceName = Mono != nullptr ? Setup.MonoTypeface : FName(TEXT("Regular"));
}

FSlateFontInfo FDSHUDText::Make(bool bDisplay, float SizePx, float Scale, int32 LetterSpacing) const
{
	return Make(bDisplay ? EDSTextStyle::Logo : EDSTextStyle::Body, SizePx, Scale, LetterSpacing);
}

FSlateFontInfo FDSHUDText::Make(EDSTextStyle Style, float SizePx, float Scale, int32 LetterSpacing) const
{
	const bool bDisplay = Style == EDSTextStyle::Logo || Style == EDSTextStyle::Heavy;
	const UObject* Font = Style == EDSTextStyle::Mono ? MonoFont.Get() : (bDisplay ? DisplayFont.Get() : BodyFont.Get());
	FName Typeface = BodyTypefaceName;
	switch (Style)
	{
	case EDSTextStyle::Logo: Typeface = DisplayTypefaceName; break;
	case EDSTextStyle::Heavy: Typeface = HeavyTypefaceName; break;
	case EDSTextStyle::Light: Typeface = LightTypefaceName; break;
	case EDSTextStyle::Mono: Typeface = MonoTypefaceName; break;
	default: break;
	}
	// Slate sizes are points at 96 DPI: 1 pt = 4/3 px.
	FSlateFontInfo Info(Font, FMath::Max(1.0f, SizePx * Scale * 0.75f), Typeface);
	Info.LetterSpacing = LetterSpacing;
	return Info;
}

FVector2D FDSHUDText::Measure(const FString& Text, const FSlateFontInfo& Font) const
{
	if (!FSlateApplication::IsInitialized() || Font.FontObject == nullptr)
	{
		return FVector2D::ZeroVector;
	}
	const TSharedRef<FSlateFontMeasure> Measurer = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	return Measurer->Measure(Text, Font);
}

FVector2D FDSHUDText::Draw(UCanvas* Canvas, const FString& Text, const FSlateFontInfo& Font, float X, float Y, const FLinearColor& Color) const
{
	if (Canvas == nullptr || Text.IsEmpty() || Font.FontObject == nullptr)
	{
		return FVector2D::ZeroVector;
	}
	FCanvasTextStringViewItem Item(FVector2D(X, Y), Text, Font, Color);
	Canvas->DrawItem(Item);
	return Measure(Text, Font);
}
