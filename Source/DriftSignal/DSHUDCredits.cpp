// Copyright Epic Games, Inc. All Rights Reserved.

// Credits of ADSHUD: logo, byline, two columns of credits, closing line, over the ending backdrop.
// They stand still in their designed place, then roll up; once gone, the controller returns to the title.
// Pixels at 1080 lines, scaled by S.

#include "DSHUD.h"
#include "DSCreditsData.h"
#include "DriftSignalPlayerController.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"

namespace DSCreditsLayout
{
	constexpr float TopY = 105.0f;
	constexpr float LogoSize = 84.0f;
	constexpr float BylineGap = 18.0f;
	constexpr float BylineSize = 20.0f;
	constexpr int32 BylineSpacing = 450;
	constexpr float ColumnsY = 372.0f;
	constexpr float ColumnGap = 55.0f;
	constexpr float RowPitch = 180.0f;
	constexpr float HeadingSize = 28.0f;
	constexpr int32 HeadingSpacing = 60;
	constexpr float TextSize = 32.0f;
	constexpr int32 TextSpacing = 20;
	constexpr float HeadingToText = 6.0f;
	constexpr float ClosingGap = 150.0f;
	constexpr float ClosingSize = 30.0f;
	constexpr float FadeInSeconds = 1.2f;
	constexpr float HintX = 148.0f;
	constexpr float HintY = 990.0f;
}

float ADSHUD::DrawLogoCentered(float Y, float SizePx, float RealNow, float Alpha)
{
	const float S = Canvas->ClipY / 1080.0f;
	// Same font and spacing as DrawLogo, measured in its three parts.
	const FSlateFontInfo Font = MenuText.Make(true, SizePx, S, 20);
	const float Width = MenuText.Measure(TEXT("DRIFT"), Font).X + MenuText.Measure(TEXT("//"), Font).X + MenuText.Measure(TEXT("SIGNAL"), Font).X;
	return DrawLogo((Canvas->ClipX - Width) * 0.5f, Y, SizePx, RealNow, Alpha);
}

void ADSHUD::DrawCredits(ADriftSignalPlayerController* Controller, float RealNow)
{
	using namespace DSCreditsLayout;
	if (CreditsStartedAt < 0.0f)
	{
		CreditsStartedAt = RealNow;
	}
	DrawEndingBackdrop(true);

	const UDSCreditsData& Data = Credits != nullptr ? *Credits : *GetDefault<UDSCreditsData>();
	const float S = Canvas->ClipY / 1080.0f;
	const float W = Canvas->ClipX;
	const float Elapsed = RealNow - CreditsStartedAt;
	const float Alpha = FMath::Clamp(Elapsed / FadeInSeconds, 0.0f, 1.0f);
	const float Offset = FMath::Max(0.0f, Elapsed - CreditsHoldSeconds) * CreditsScrollSpeed * S;
	auto Faded = [Alpha](FLinearColor Color) { Color.A *= Alpha; return Color; };

	// Logo and byline.
	float Y = TopY * S - Offset;
	const float LogoH = DrawLogoCentered(Y, LogoSize, RealNow, Alpha);
	Y += LogoH + BylineGap * S;
	const FSlateFontInfo BylineFont = MenuText.Make(EDSTextStyle::Body, BylineSize, S, BylineSpacing);
	const FString Byline = Data.Byline.ToString();
	const FVector2D BylineSize2 = MenuText.Measure(Byline, BylineFont);
	MenuText.Draw(Canvas, Byline, BylineFont, (W - BylineSize2.X) * 0.5f, Y, Faded(MenuMutedColor));

	// Two columns meeting at the middle: left right-aligned, right left-aligned, rows at a fixed pitch.
	const FSlateFontInfo HeadingFont = MenuText.Make(EDSTextStyle::Body, HeadingSize, S, HeadingSpacing);
	const FSlateFontInfo TextFont = MenuText.Make(EDSTextStyle::Body, TextSize, S, TextSpacing);
	const float ColumnsTop = ColumnsY * S - Offset;
	int32 Rows[2] = { 0, 0 };
	float Bottom = ColumnsTop;
	for (const FDSCreditsEntry& Entry : Data.Entries)
	{
		const int32 Column = FMath::Clamp(Entry.Column, 0, 1);
		const float RowY = ColumnsTop + Rows[Column] * RowPitch * S;
		++Rows[Column];

		const FString Heading = Entry.Heading.ToString();
		const FVector2D HeadingSize2 = MenuText.Measure(Heading, HeadingFont);
		const float HeadingX = Column == 0 ? W * 0.5f - ColumnGap * S - HeadingSize2.X : W * 0.5f + ColumnGap * S;
		MenuText.Draw(Canvas, Heading, HeadingFont, HeadingX, RowY, Faded(CreditsHeadingColor));

		// A credit's text may run over several lines.
		float LineY = RowY + HeadingSize2.Y + HeadingToText * S;
		TArray<FString> Lines;
		Entry.Text.ToString().ParseIntoArrayLines(Lines, false);
		for (const FString& Line : Lines)
		{
			const FVector2D LineSize = MenuText.Measure(Line, TextFont);
			const float LineX = Column == 0 ? W * 0.5f - ColumnGap * S - LineSize.X : W * 0.5f + ColumnGap * S;
			MenuText.Draw(Canvas, Line, TextFont, LineX, LineY, Faded(MenuTextColor));
			LineY += LineSize.Y;
		}
		Bottom = FMath::Max(Bottom, LineY);
	}

	// Closing line with a soft glow: the same text drawn faint and offset around it, then sharp on top.
	const FSlateFontInfo ClosingFont = MenuText.Make(EDSTextStyle::Body, ClosingSize, S, 20);
	const FString Closing = Data.Closing.ToString();
	const FVector2D ClosingSize2 = MenuText.Measure(Closing, ClosingFont);
	const float ClosingX = (W - ClosingSize2.X) * 0.5f;
	const float ClosingY = Bottom + ClosingGap * S;
	FLinearColor Glow = CreditsClosingColor;
	Glow.A = 0.12f * Alpha;
	const float G = 2.0f * S;
	const FVector2D GlowOffsets[4] = { FVector2D(-G, 0.0f), FVector2D(G, 0.0f), FVector2D(0.0f, -G), FVector2D(0.0f, G) };
	for (const FVector2D& Shift : GlowOffsets)
	{
		MenuText.Draw(Canvas, Closing, ClosingFont, ClosingX + Shift.X, ClosingY + Shift.Y, Glow);
	}
	MenuText.Draw(Canvas, Closing, ClosingFont, ClosingX, ClosingY, Faded(CreditsClosingColor));

	DrawKeyHint(HintX * S, HintY * S, TEXT(""), TEXT("ENTER"), TEXT("SKIP"), false);

	// Everything has rolled off the top: back to the title.
	if (ClosingY + ClosingSize2.Y < 0.0f && Controller != nullptr)
	{
		Controller->FinishCredits();
	}
}
