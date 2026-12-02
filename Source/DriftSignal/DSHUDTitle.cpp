// Copyright Epic Games, Inc. All Rights Reserved.

// Title and frequencies screen of ADSHUD. Layout values are pixels at 1080 lines, scaled by S = ClipY / 1080.

#include "DSHUD.h"
#include "DriftSignalPlayerController.h"
#include "DSSignalSubsystem.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"

namespace DSTitleLayout
{
	constexpr float FrameX = 96.0f;
	constexpr float FrameTop = 150.0f;
	constexpr float FrameBottom = 935.0f;
	constexpr float TextX = 130.0f;
	constexpr float RadioLineY = 176.0f;
	constexpr float LogoY = 206.0f;
	constexpr float LogoSize = 104.0f;
	constexpr float TaglineSize = 27.0f;
	constexpr float MenuX = 148.0f;
	constexpr float MenuY = 500.0f;
	constexpr float MenuStep = 84.0f;
	constexpr float MenuSize = 38.0f;
	constexpr float WaveY = 921.0f;
	constexpr float LineEndX = 760.0f;
	constexpr float HintY = 990.0f;
	constexpr float HintSize = 18.0f;
	constexpr float ShadeWidthShare = 0.62f;
	constexpr float GlitchPeriod = 3.7f;
	constexpr float GlitchBurst = 0.14f;
}

float ADSHUD::DrawLogo(float X, float Y, float SizePx, float RealNow, float Alpha)
{
	const float S = Canvas->ClipY / 1080.0f;
	const FSlateFontInfo Font = MenuText.Make(true, SizePx, S, 20);

	FLinearColor Letters = MenuTextColor;
	Letters.A *= Alpha;
	const FVector2D Drift = MenuText.Draw(Canvas, TEXT("DRIFT"), Font, X, Y, Letters);

	// Slashes: steady with a faint shimmer, and a short jittered burst every few seconds.
	const float Cycle = FMath::Fmod(RealNow, DSTitleLayout::GlitchPeriod);
	const bool bBurst = Cycle < DSTitleLayout::GlitchBurst;
	FLinearColor Slash = MenuAccentColor;
	Slash.A *= (0.9f + 0.1f * FMath::Sin(RealNow * 7.0f)) * Alpha;
	float JitterX = 0.0f;
	if (bBurst)
	{
		JitterX = FMath::Sin(RealNow * 97.0f) * 4.0f * S;
		FLinearColor Ghost = MenuLineColor;
		Ghost.A = 0.55f * Alpha;
		MenuText.Draw(Canvas, TEXT("//"), Font, X + Drift.X - JitterX * 1.5f, Y, Ghost);
		Slash.A *= 0.6f;
	}
	const FVector2D Slashes = MenuText.Draw(Canvas, TEXT("//"), Font, X + Drift.X + JitterX, Y, Slash);

	const FVector2D Signal = MenuText.Draw(Canvas, TEXT("SIGNAL"), Font, X + Drift.X + Slashes.X, Y, Letters);
	return FMath::Max3(Drift.Y, Slashes.Y, Signal.Y);
}

void ADSHUD::DrawWaveLine(float X0, float X1, float Y, float Amplitude, float Wavelength, float RealNow, const FLinearColor& Color, float Thickness, float CalmFrom, float FadeFrom, float FadeInTo)
{
	const int32 Steps = FMath::Clamp(FMath::RoundToInt((X1 - X0) / 4.0f), 16, 240);
	float PrevX = X0;
	float PrevY = Y;
	for (int32 Step = 1; Step <= Steps; ++Step)
	{
		const float T = static_cast<float>(Step) / Steps;
		const float X = FMath::Lerp(X0, X1, T);
		// 1 up to CalmFrom, smoothly 0 by the end of the calm stretch, so the wave flattens without a kink.
		const float Height = 1.0f - FMath::SmoothStep(CalmFrom, FMath::Min(1.0f, CalmFrom + 0.4f), T);
		const float Fy = Y - Amplitude * Height * FMath::Sin((X - X0) / Wavelength * 2.0f * PI - RealNow * 1.2f);
		FLinearColor Segment = Color;
		Segment.A *= 1.0f - FMath::SmoothStep(FadeFrom, 1.0f, T);
		if (FadeInTo > 0.0f)
		{
			Segment.A *= FMath::SmoothStep(0.0f, FadeInTo, T);
		}
		DrawLine(PrevX, PrevY, X, Fy, Segment, Thickness);
		PrevX = X;
		PrevY = Fy;
	}
}

void ADSHUD::DrawKeyHint(float X, float Y, const TCHAR* Action, const TCHAR* KeyWord, const TCHAR* KeyAction, bool bArrows)
{
	const float S = Canvas->ClipY / 1080.0f;
	const FSlateFontInfo Font = MenuText.Make(EDSTextStyle::Mono, DSTitleLayout::HintSize, S, 120);
	const FVector2D Probe = MenuText.Measure(TEXT("A"), Font);
	float Cursor = X;

	if (bArrows)
	{
		// Drawn arrows, so the hint does not depend on the font having arrow glyphs.
		const float H = Probe.Y * 0.62f;
		const float Top = Y + (Probe.Y - H) * 0.5f;
		const float Head = 4.0f * S;
		const FLinearColor Color = MenuMutedColor;
		for (int32 Index = 0; Index < 2; ++Index)
		{
			const float AX = Cursor + Head;
			const bool bUp = Index == 0;
			const float Tip = bUp ? Top : Top + H;
			const float Tail = bUp ? Top + H : Top;
			const float Dir = bUp ? 1.0f : -1.0f;
			DrawLine(AX, Tail, AX, Tip, Color, 1.5f * S);
			DrawLine(AX, Tip, AX - Head, Tip + Head * Dir, Color, 1.5f * S);
			DrawLine(AX, Tip, AX + Head, Tip + Head * Dir, Color, 1.5f * S);
			Cursor += Head * 2.0f + 8.0f * S;
		}
		Cursor += 6.0f * S;
	}

	if (Action != nullptr && Action[0] != 0)
	{
		Cursor += MenuText.Draw(Canvas, Action, Font, Cursor, Y, MenuMutedColor).X + 34.0f * S;
	}
	FLinearColor Key = MenuAccentColor;
	Key.A = 0.85f;
	Cursor += MenuText.Draw(Canvas, KeyWord, Font, Cursor, Y, Key).X + 10.0f * S;
	MenuText.Draw(Canvas, KeyAction, Font, Cursor, Y, MenuMutedColor);
}

void ADSHUD::DrawTitleScreen(ADriftSignalPlayerController* Controller, float RealNow)
{
	using namespace DSTitleLayout;
	const float S = Canvas->ClipY / 1080.0f;
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;

	// Shade: dark purple on the left so the text reads over the live scene; clear past the middle.
	MenuBatch.Reset();
	const FLinearColor Clear(MenuShadeColor.R, MenuShadeColor.G, MenuShadeColor.B, 0.0f);
	const float ShadeW = W * ShadeWidthShare;
	MenuBatch.AddTriangle(FVector2D(0.0f, 0.0f), FVector2D(ShadeW, 0.0f), FVector2D(ShadeW, H), MenuShadeColor, Clear, Clear);
	MenuBatch.AddTriangle(FVector2D(0.0f, 0.0f), FVector2D(ShadeW, H), FVector2D(0.0f, H), MenuShadeColor, Clear, MenuShadeColor);

	// Radio dot before the frequency line.
	const FSlateFontInfo SmallFont = MenuText.Make(EDSTextStyle::Mono, 20.0f, S, 60);
	const FVector2D SmallSize = MenuText.Measure(TEXT("A"), SmallFont);
	MenuBatch.AddDisc(FVector2D(TextX * S + 5.0f * S, RadioLineY * S + SmallSize.Y * 0.52f), 4.5f * S, 12, MenuMutedColor);

	const UWorld* World = GetWorld();
	const UDSSignalSubsystem* Signals = World != nullptr ? World->GetSubsystem<UDSSignalSubsystem>() : nullptr;
	const int32 Selected = Controller->GetMenuSelection();
	const bool bFrequencies = Controller->GetMenuMode() == EDSMenuMode::Frequencies;

	// Selection arrow, filled, left of the selected line.
	const FSlateFontInfo MenuFont = MenuText.Make(false, MenuSize, S, 40);
	const FVector2D LineSize = MenuText.Measure(TEXT("A"), MenuFont);
	const int32 ArrowRow = bFrequencies ? -1 : Selected;
	if (ArrowRow >= 0)
	{
		const float Mid = (MenuY + MenuStep * ArrowRow) * S + LineSize.Y * 0.5f;
		const float AX = (MenuX - 30.0f) * S;
		MenuBatch.AddTriangle(FVector2D(AX, Mid - 8.0f * S), FVector2D(AX + 12.0f * S, Mid), FVector2D(AX, Mid + 8.0f * S), MenuAccentColor);
	}
	MenuBatch.Draw(Canvas);

	// Frame: a thin vertical line with a short bevel at the top.
	// At least 1.5 px: a thinner vertical canvas line dropped out in the first PIE capture.
	const FLinearColor Frame(MenuLineColor.R, MenuLineColor.G, MenuLineColor.B, MenuLineColor.A * 0.8f);
	const float FrameThickness = FMath::Max(1.5f, 1.2f * S);
	DrawLine(FrameX * S, (FrameTop + 20.0f) * S, FrameX * S, FrameBottom * S, Frame, FrameThickness);
	DrawLine(FrameX * S, (FrameTop + 20.0f) * S, (FrameX + 20.0f) * S, FrameTop * S, Frame, FrameThickness);

	// Wave along the bottom, drifting slowly. Its height eases to nothing on the way right, so it settles into a
	// flat line, which then fades out.
	DrawWaveLine(FrameX * S, LineEndX * S, WaveY * S, 11.0f * S, 52.0f * S, RealNow, MenuLineColor, FMath::Max(1.5f, 1.4f * S), 0.45f, 0.8f);

	// Radio line, logo, tagline.
	MenuText.Draw(Canvas, TitleRadioLine, SmallFont, (TextX + 18.0f) * S, RadioLineY * S, MenuMutedColor);
	const float LogoH = DrawLogo(TextX * S - 4.0f * S, LogoY * S, LogoSize, RealNow);
	const FSlateFontInfo TaglineFont = MenuText.Make(false, TaglineSize, S, 10);
	MenuText.Draw(Canvas, TEXT("Every turn leaves a signal."), TaglineFont, TextX * S, LogoY * S + LogoH + 6.0f * S, MenuMutedColor);

	const int32 Locked = Signals != nullptr ? Signals->GetLockedCount() : 0;
	const int32 Total = Signals != nullptr ? Signals->GetSignalCount() : 0;

	if (!bFrequencies)
	{
		const FString Lines[3] = {
			TEXT("TUNE IN"),
			FString::Printf(TEXT("FREQUENCIES %d/%d"), Locked, Total),
			TEXT("QUIT")
		};
		for (int32 Index = 0; Index < 3; ++Index)
		{
			MenuText.Draw(Canvas, Lines[Index], MenuFont, MenuX * S, (MenuY + MenuStep * Index) * S, Index == Selected ? MenuTextColor : MenuMutedColor);
		}
		DrawKeyHint(MenuX * S, HintY * S, TEXT("SELECT"), TEXT("ENTER"), TEXT("CONFIRM"), true);
		return;
	}

	// Frequencies: the count, the locked names, then the hint to go back.
	const FSlateFontInfo CountFont = MenuText.Make(EDSTextStyle::Heavy, 46.0f, S, 20);
	const FVector2D CountSize = MenuText.Draw(Canvas, FString::Printf(TEXT("%d/%d"), Locked, Total), CountFont, MenuX * S, (MenuY - 18.0f) * S, MenuTextColor);
	const FSlateFontInfo NameFont = MenuText.Make(false, 26.0f, S, 40);
	TArray<FString> Names;
	if (Signals != nullptr)
	{
		Signals->GetLockedDisplayNames(Names);
	}
	float Y = (MenuY - 18.0f) * S + CountSize.Y + 14.0f * S;
	if (Names.Num() == 0)
	{
		MenuText.Draw(Canvas, TEXT("No frequencies locked yet."), NameFont, MenuX * S, Y, MenuMutedColor);
	}
	for (const FString& Name : Names)
	{
		Y += MenuText.Draw(Canvas, Name.ToUpper(), NameFont, MenuX * S, Y, MenuMutedColor).Y + 10.0f * S;
	}
	DrawKeyHint(MenuX * S, HintY * S, TEXT(""), TEXT("ENTER"), TEXT("BACK"), false);
}
