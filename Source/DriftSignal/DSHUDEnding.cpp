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
	constexpr float LockedLineY = 150.0f;
	constexpr float LockedLineSize = 24.0f;
	constexpr float BarsBottomY = 410.0f;
	constexpr float BarWidth = 31.0f;
	constexpr float BarPitch = 69.0f;
	constexpr float BarFirstHeight = 50.0f;
	constexpr float BarHeightStep = 35.0f;
	constexpr float BarFadeSeconds = 0.25f;
	constexpr float CountY = 440.0f;
	constexpr float CountSize = 170.0f;
	constexpr float WordY = 640.0f;
	constexpr float WordSize = 80.0f;
	constexpr float WaveY = 790.0f;
	constexpr float WaveWidthShare = 0.56f;
	constexpr float QuietY = 860.0f;
	constexpr float QuietSize = 30.0f;
	constexpr float TextFadeSeconds = 0.8f;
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

void ADSHUD::DrawEndingScreen(ADriftSignalPlayerController* Controller, float RealNow)
{
	const float Shade = UpdateBackgroundBlur(true);
	DrawRect(FLinearColor(MenuShadeColor.R, MenuShadeColor.G, MenuShadeColor.B, EndingDarken * Shade), 0.0f, 0.0f, Canvas->ClipX, Canvas->ClipY);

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
	const UDSSignalSubsystem* Signals = GetWorld() != nullptr ? GetWorld()->GetSubsystem<UDSSignalSubsystem>() : nullptr;
	const int32 Locked = Signals != nullptr ? Signals->GetLockedCount() : 0;
	const int32 Total = Signals != nullptr ? FMath::Max(1, Signals->GetSignalCount()) : 5;
	const float TextAlpha = FMath::Clamp(Elapsed / TextFadeSeconds, 0.0f, 1.0f);
	auto Faded = [TextAlpha](FLinearColor Color) { Color.A *= TextAlpha; return Color; };
	auto DrawCentered = [&](const FString& Text, const FSlateFontInfo& Font, float Y, const FLinearColor& Color)
	{
		const FVector2D Size = MenuText.Measure(Text, Font);
		MenuText.Draw(Canvas, Text, Font, (W - Size.X) * 0.5f, Y, Color);
		return Size;
	};

	// "● LAST TRANSMISSION — LOCKED"
	const FSlateFontInfo SmallFont = MenuText.Make(false, LockedLineSize, S, 80);
	const FVector2D LockedSize = DrawCentered(EndingLockedLine, SmallFont, LockedLineY * S, Faded(MenuMutedColor));

	// Bars rising left to right; each lights up in turn, the last one in the accent color, all with a soft glow.
	MenuBatch.Reset();
	MenuBatch.AddDisc(FVector2D((W - LockedSize.X) * 0.5f - 16.0f * S, LockedLineY * S + LockedSize.Y * 0.5f), 5.0f * S, 12, Faded(MenuMutedColor));
	const float RowW = (BarPitch * (Total - 1) + BarWidth) * S;
	const float Left = (W - RowW) * 0.5f;
	const float FirstBarAt = TextFadeSeconds * 0.5f;
	for (int32 Index = 0; Index < Total; ++Index)
	{
		const float Lit = FMath::Clamp((Elapsed - FirstBarAt - Index * EndingBarStepSeconds) / BarFadeSeconds, 0.0f, 1.0f);
		const bool bLast = Index == Total - 1;
		const FLinearColor Base = bLast ? MenuAccentColor : SignalColor;
		const float H = (BarFirstHeight + BarHeightStep * Index) * S;
		const FVector2D TopLeft(Left + BarPitch * Index * S, BarsBottomY * S - H);
		const FVector2D Size(BarWidth * S, H);

		FLinearColor Dim = Base;
		Dim.A = 0.08f * TextAlpha;
		MenuBatch.AddRect(TopLeft, Size, Dim);
		if (Lit <= 0.0f)
		{
			continue;
		}
		const float Pulse = 0.9f + 0.1f * FMath::Sin(RealNow * 2.0f + Index);
		FLinearColor Glow = Base;
		Glow.A = 0.07f * Lit * Pulse;
		MenuBatch.AddRect(TopLeft - FVector2D(12.0f, 12.0f) * S, Size + FVector2D(24.0f, 24.0f) * S, Glow);
		Glow.A = 0.14f * Lit * Pulse;
		MenuBatch.AddRect(TopLeft - FVector2D(5.0f, 5.0f) * S, Size + FVector2D(10.0f, 10.0f) * S, Glow);
		FLinearColor Fill = Base;
		Fill.A = Lit;
		MenuBatch.AddRect(TopLeft, Size, Fill);
	}
	MenuBatch.Draw(Canvas);

	// "5/5", "FREQUENCIES", a calm wave with a soft glow, the closing line.
	DrawCentered(FString::Printf(TEXT("%d/%d"), Locked, Total), MenuText.Make(true, CountSize, S, 0), CountY * S, Faded(MenuTextColor));
	DrawCentered(TEXT("FREQUENCIES"), MenuText.Make(false, WordSize, S, 60), WordY * S, Faded(MenuTextColor));

	const float WaveW = W * WaveWidthShare;
	FLinearColor WaveGlow = MenuLineColor;
	WaveGlow.A = 0.18f * TextAlpha;
	DrawWaveLine((W - WaveW) * 0.5f, (W + WaveW) * 0.5f, WaveY * S, 7.0f * S, 70.0f * S, RealNow * 0.5f, WaveGlow, 5.0f * S, 1.0f, 0.88f);
	FLinearColor Wave = MenuLineColor;
	Wave.A = FMath::Min(1.0f, MenuLineColor.A * 1.6f) * TextAlpha;
	DrawWaveLine((W - WaveW) * 0.5f, (W + WaveW) * 0.5f, WaveY * S, 7.0f * S, 70.0f * S, RealNow * 0.5f, Wave, 1.6f * S, 1.0f, 0.88f);

	DrawCentered(EndingQuietLine, MenuText.Make(false, QuietSize, S, 10), QuietY * S, Faded(MenuMutedColor));

	if (Elapsed >= FirstBarAt + Total * EndingBarStepSeconds)
	{
		DrawKeyHint(HintX * S, HintY * S, TEXT(""), TEXT("ENTER"), TEXT("CONTINUE"), false);
	}
}
