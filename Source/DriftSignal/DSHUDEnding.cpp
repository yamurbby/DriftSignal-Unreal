// Copyright Epic Games, Inc. All Rights Reserved.

// Ending screens of ADSHUD: the last transmission message, then the 5/5 screen. Pixels at 1080 lines, scaled by S.

#include "DSHUD.h"
#include "DriftSignalPlayerController.h"
#include "DSSignalSubsystem.h"
#include "Components/PostProcessComponent.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"

namespace DSEndingLayout
{
	constexpr float HintX = 148.0f;
	constexpr float HintY = 990.0f;
	constexpr float MessageSize = 34.0f;
	constexpr float MessageMaxWidth = 1100.0f;

	// 5/5 screen: one centred group, about half the screen height.
	constexpr float LabelSize = 18.0f;
	constexpr int32 LabelSpacing = 160;
	constexpr float GapLabelToBars = 42.0f;
	constexpr float BarWidth = 19.0f;
	constexpr float BarPitch = 31.0f;
	constexpr float BarFirstHeight = 36.0f;
	constexpr float BarHeightStep = 17.0f;
	constexpr float BarCorner = 3.0f;
	constexpr float BarFadeSeconds = 0.25f;
	constexpr float GapBarsToCount = 30.0f;
	constexpr float CountSize = 120.0f;
	constexpr float GapCountToWord = 0.0f;
	constexpr float WordSize = 42.0f;
	constexpr int32 WordSpacing = 450;
	constexpr float GapWordToWave = 48.0f;
	constexpr float WaveAmplitude = 2.5f;
	constexpr float WaveLength = 52.0f;
	constexpr float WaveWidthOverText = 1.35f;
	constexpr float GapWaveToLine = 48.0f;
	constexpr float LineSize = 21.0f;
	constexpr float LineDim = 0.65f;
	constexpr float TextFadeSeconds = 0.8f;

	// Vignette: clear inside this share of the screen, darkest at the edges.
	constexpr float VignetteInner = 0.22f;
}

float ADSHUD::UpdateBackgroundBlur(bool bOn)
{
	const float Now = GetWorld() != nullptr ? GetWorld()->GetRealTimeSeconds() : 0.0f;
	const float Delta = LastBlurUpdate < 0.0f ? 0.0f : FMath::Clamp(Now - LastBlurUpdate, 0.0f, 0.1f);
	LastBlurUpdate = Now;
	BlurAmount = FMath::FInterpConstantTo(BlurAmount, bOn ? 1.0f : 0.0f, Delta, 1.0f / EndingBlurSeconds);

	if (BlurVolume != nullptr)
	{
		// Focus a few centimetres in front of the lens, wide open: everything in the scene falls out of focus.
		FPostProcessSettings& Post = BlurVolume->Settings;
		Post.bOverride_DepthOfFieldFocalDistance = true;
		Post.DepthOfFieldFocalDistance = 10.0f;
		Post.bOverride_DepthOfFieldFstop = true;
		Post.DepthOfFieldFstop = EndingBlurFstop;
		Post.bOverride_DepthOfFieldMinFstop = true;
		Post.DepthOfFieldMinFstop = EndingBlurFstop;
		Post.bOverride_DepthOfFieldSensorWidth = true;
		Post.DepthOfFieldSensorWidth = EndingBlurSensorWidthMm;
		BlurVolume->BlendWeight = BlurAmount;
	}
	return BlurAmount;
}

float ADSHUD::DrawEndingBackdrop(bool bOn)
{
	using namespace DSEndingLayout;
	const float Shade = UpdateBackgroundBlur(bOn);
	if (Shade <= 0.0f)
	{
		return Shade;
	}
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;

	// Dark purple layer over the blurred scene.
	DrawRect(FLinearColor(MenuShadeColor.R, MenuShadeColor.G, MenuShadeColor.B, EndingDarken * Shade), 0.0f, 0.0f, W, H);

	// Vignette: four bands from the screen edge (dark) to an inner rectangle (clear), colors blended per vertex.
	const FLinearColor Edge(MenuShadeColor.R * 0.5f, MenuShadeColor.G * 0.5f, MenuShadeColor.B * 0.5f, EndingVignette * Shade);
	const FLinearColor Clear(Edge.R, Edge.G, Edge.B, 0.0f);
	const FVector2D O0(0.0f, 0.0f), O1(W, 0.0f), O2(W, H), O3(0.0f, H);
	const FVector2D I0(W * VignetteInner, H * VignetteInner), I1(W * (1.0f - VignetteInner), H * VignetteInner);
	const FVector2D I2(W * (1.0f - VignetteInner), H * (1.0f - VignetteInner)), I3(W * VignetteInner, H * (1.0f - VignetteInner));
	MenuBatch.Reset();
	auto Band = [this, &Edge, &Clear](const FVector2D& OA, const FVector2D& OB, const FVector2D& IB, const FVector2D& IA)
	{
		MenuBatch.AddTriangle(OA, OB, IB, Edge, Edge, Clear);
		MenuBatch.AddTriangle(OA, IB, IA, Edge, Clear, Clear);
	};
	Band(O0, O1, I1, I0);
	Band(O1, O2, I2, I1);
	Band(O2, O3, I3, I2);
	Band(O3, O0, I0, I3);
	MenuBatch.Draw(Canvas);
	return Shade;
}

void ADSHUD::DrawEndingScreen(ADriftSignalPlayerController* Controller, float RealNow)
{
	// Both ending screens share this one backdrop; only the foreground differs.
	DrawEndingBackdrop(true);

	const float Elapsed = FMath::Max(0.0f, RealNow - Controller->GetEndingPhaseStartedAt());
	if (Controller->GetEndingPhase() == 0)
	{
		DrawEndingMessage(Controller, Elapsed);
	}
	else
	{
		DrawEndingSummary(Elapsed, RealNow);
	}
}

void ADSHUD::DrawEndingMessage(ADriftSignalPlayerController* Controller, float Elapsed)
{
	using namespace DSEndingLayout;
	const UDSSignalSubsystem* Signals = GetWorld() != nullptr ? GetWorld()->GetSubsystem<UDSSignalSubsystem>() : nullptr;
	if (Signals == nullptr)
	{
		return;
	}
	const float S = Canvas->ClipY / 1080.0f;
	const FSlateFontInfo Font = MenuText.Make(false, MessageSize, S, 10);

	// Word wrap by measured width; a newline forces a break.
	const FString Full = Signals->GetEndingText().ToString();
	TArray<FString> Lines;
	FString Line;
	FString Word;
	auto FlushWord = [&]()
	{
		if (Word.IsEmpty())
		{
			return;
		}
		const FString Candidate = Line.IsEmpty() ? Word : Line + TEXT(" ") + Word;
		if (!Line.IsEmpty() && MenuText.Measure(Candidate, Font).X > MessageMaxWidth * S)
		{
			Lines.Add(Line);
			Line = Word;
		}
		else
		{
			Line = Candidate;
		}
		Word.Reset();
	};
	for (const TCHAR Char : Full)
	{
		if (Char == TEXT(' ') || Char == TEXT('\n'))
		{
			FlushWord();
			if (Char == TEXT('\n'))
			{
				Lines.Add(Line);
				Line.Reset();
			}
			continue;
		}
		Word.AppendChar(Char);
	}
	FlushWord();
	Lines.Add(Line);

	// Typing starts once the scene has gone dark; the budget counts characters across lines.
	const float Typing = Elapsed - Controller->EndingFadeSeconds;
	int32 Budget = Typing <= 0.0f ? 0 : FMath::FloorToInt(Typing * Controller->EndingCharsPerSecond);
	const float LineH = MenuText.Measure(TEXT("Ag"), Font).Y + 12.0f * S;
	float Y = (Canvas->ClipY - Lines.Num() * LineH) * 0.5f;
	for (const FString& Wrapped : Lines)
	{
		if (Budget <= 0)
		{
			break;
		}
		const float Width = MenuText.Measure(Wrapped, Font).X;
		MenuText.Draw(Canvas, Wrapped.Left(Budget), Font, (Canvas->ClipX - Width) * 0.5f, Y, MenuTextColor);
		Budget -= Wrapped.Len() + 1;
		Y += LineH;
	}

	if (Elapsed >= Controller->GetEndingMessageSeconds())
	{
		DrawKeyHint(HintX * S, HintY * S, TEXT(""), TEXT("ENTER"), TEXT("CONTINUE"), false);
	}
}

void ADSHUD::DrawEndingSummary(float Elapsed, float RealNow)
{
	using namespace DSEndingLayout;
	const float S = Canvas->ClipY / 1080.0f;
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const UDSSignalSubsystem* Signals = GetWorld() != nullptr ? GetWorld()->GetSubsystem<UDSSignalSubsystem>() : nullptr;
	const int32 Locked = Signals != nullptr ? Signals->GetLockedCount() : 0;
	const int32 Total = Signals != nullptr ? FMath::Max(1, Signals->GetSignalCount()) : 5;
	const float TextAlpha = FMath::Clamp(Elapsed / TextFadeSeconds, 0.0f, 1.0f);
	auto Faded = [TextAlpha](FLinearColor Color, float Share = 1.0f) { Color.A *= TextAlpha * Share; return Color; };

	// Measure the whole group first, then centre it vertically.
	const FString Count = FString::Printf(TEXT("%d/%d"), Locked, Total);
	const FString Word = TEXT("FREQUENCIES");
	const FSlateFontInfo LabelFont = MenuText.Make(EDSTextStyle::Body, LabelSize, S, LabelSpacing);
	const FSlateFontInfo CountFont = MenuText.Make(EDSTextStyle::Heavy, CountSize, S, 0);
	const FSlateFontInfo WordFont = MenuText.Make(EDSTextStyle::Light, WordSize, S, WordSpacing);
	const FSlateFontInfo LineFont = MenuText.Make(EDSTextStyle::Body, LineSize, S, 10);
	const FVector2D LabelSize2 = MenuText.Measure(EndingLockedLine, LabelFont);
	const FVector2D CountSize2 = MenuText.Measure(Count, CountFont);
	const FVector2D WordSize2 = MenuText.Measure(Word, WordFont);
	const FVector2D LineSize2 = MenuText.Measure(EndingQuietLine, LineFont);
	const float BarsH = (BarFirstHeight + BarHeightStep * (Total - 1)) * S;
	const float GroupH = LabelSize2.Y + GapLabelToBars * S + BarsH + GapBarsToCount * S + CountSize2.Y + GapCountToWord * S
		+ WordSize2.Y + GapWordToWave * S + GapWaveToLine * S + LineSize2.Y;
	float Y = (H - GroupH) * 0.5f;

	auto DrawCentered = [&](const FString& Text, const FSlateFontInfo& Font, const FVector2D& Size, const FLinearColor& Color)
	{
		MenuText.Draw(Canvas, Text, Font, (W - Size.X) * 0.5f, Y, Color);
		Y += Size.Y;
	};

	// "● LAST TRANSMISSION — LOCKED"
	MenuBatch.Reset();
	MenuBatch.AddDisc(FVector2D((W - LabelSize2.X) * 0.5f - 14.0f * S, Y + LabelSize2.Y * 0.5f), 3.5f * S, 12, Faded(MenuMutedColor));
	DrawCentered(EndingLockedLine, LabelFont, LabelSize2, Faded(MenuMutedColor));
	Y += GapLabelToBars * S;

	// Bars: plain fills with rounded corners and a soft glow, rising left to right, lit one by one.
	const float RowW = (BarPitch * (Total - 1) + BarWidth) * S;
	const float Left = (W - RowW) * 0.5f;
	const float Bottom = Y + BarsH;
	const float FirstBarAt = TextFadeSeconds * 0.5f;
	const float GlowGrow[3] = { 3.0f, 7.0f, 12.0f };
	const float GlowAlpha[3] = { 0.16f, 0.07f, 0.03f };
	for (int32 Index = 0; Index < Total; ++Index)
	{
		const float Lit = FMath::Clamp((Elapsed - FirstBarAt - Index * EndingBarStepSeconds) / BarFadeSeconds, 0.0f, 1.0f);
		if (Lit <= 0.0f)
		{
			continue;
		}
		const FLinearColor Base = Index == Total - 1 ? MenuAccentColor : SignalColor;
		const float BarH = (BarFirstHeight + BarHeightStep * Index) * S;
		const FVector2D TopLeft(Left + BarPitch * Index * S, Bottom - BarH);
		const FVector2D Size(BarWidth * S, BarH);
		for (int32 Layer = 2; Layer >= 0; --Layer)
		{
			FLinearColor Glow = Base;
			Glow.A = GlowAlpha[Layer] * Lit;
			const float Grow = GlowGrow[Layer] * S;
			MenuBatch.AddRoundedRect(TopLeft - FVector2D(Grow, Grow), Size + FVector2D(Grow, Grow) * 2.0f, (BarCorner + GlowGrow[Layer]) * S, Glow);
		}
		FLinearColor Fill = Base;
		Fill.A = Lit;
		MenuBatch.AddRoundedRect(TopLeft, Size, BarCorner * S, Fill);
	}
	MenuBatch.Draw(Canvas);
	Y = Bottom + GapBarsToCount * S;

	// "5/5" heavy, "FREQUENCIES" light and widely spaced.
	DrawCentered(Count, CountFont, CountSize2, Faded(MenuTextColor));
	Y += GapCountToWord * S;
	DrawCentered(Word, WordFont, WordSize2, Faded(MenuTextColor, 0.9f));
	Y += GapWordToWave * S;

	// Thin electric blue wave with a soft glow, a little wider than the text, calm and low.
	const float WaveW = FMath::Max(CountSize2.X, WordSize2.X) * WaveWidthOverText;
	const float X0 = (W - WaveW) * 0.5f;
	const float X1 = (W + WaveW) * 0.5f;
	const float Phase = RealNow * 0.4f;
	// Screen pixels, not scaled: a 1.5 px core with a faint halo.
	const float Thick[3] = { 5.0f, 2.5f, 1.5f };
	const float Alpha[3] = { 0.06f, 0.14f, 1.0f };
	for (int32 Pass = 0; Pass < 3; ++Pass)
	{
		FLinearColor Color = EndingWaveColor;
		Color.A *= Alpha[Pass] * TextAlpha;
		DrawWaveLine(X0, X1, Y, WaveAmplitude * S, WaveLength * S, Phase, Color, Thick[Pass], 1.0f, 0.85f, 0.15f);
	}
	Y += GapWaveToLine * S;

	DrawCentered(EndingQuietLine, LineFont, LineSize2, Faded(MenuMutedColor, LineDim));

	if (Elapsed >= FirstBarAt + Total * EndingBarStepSeconds)
	{
		DrawKeyHint(HintX * S, HintY * S, TEXT(""), TEXT("ENTER"), TEXT("CONTINUE"), false);
	}
}
