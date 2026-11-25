// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSHUDDial.h"
#include "DSHUDStyle.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/HUD.h"

namespace
{
	constexpr int32 ArcSegments = 48;
	constexpr int32 DotSegments = 12;
	constexpr float TickInsetPixels = 3.0f;
	constexpr float MinorTickShare = 0.55f;

	// FStrings built once, so drawing them does not allocate.
	const FString BandNames[3] = { TEXT("SHALLOW"), TEXT("MID"), TEXT("DEEP") };
	const FString UnitText(TEXT("KM/H"));
	const EDSDriftBand BandSlots[3] = { EDSDriftBand::Shallow, EDSDriftBand::Mid, EDSDriftBand::Deep };

	FVector2D OnArc(const FVector2D& Center, float Radius, float Angle)
	{
		return Center + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius;
	}

	void DrawFrame(UCanvas* Canvas, const FVector2D& TopLeft, const FVector2D& Size, float Thickness, const FLinearColor& Color)
	{
		const FVector2D TR = TopLeft + FVector2D(Size.X, 0.0f);
		const FVector2D BR = TopLeft + Size;
		const FVector2D BL = TopLeft + FVector2D(0.0f, Size.Y);
		Canvas->K2_DrawLine(TopLeft, TR, Thickness, Color);
		Canvas->K2_DrawLine(TR, BR, Thickness, Color);
		Canvas->K2_DrawLine(BR, BL, Thickness, Color);
		Canvas->K2_DrawLine(BL, TopLeft, Thickness, Color);
	}
}

void FDSHUDDial::Draw(AHUD& Hud, UCanvas* Canvas, const UDSHUDStyle& Style, const FDSHUDDialInput& Input)
{
	UFont* BigFont = UEngine::GetLargeFont();
	UFont* SmallFont = UEngine::GetSmallFont();
	if (Canvas == nullptr || BigFont == nullptr || SmallFont == nullptr)
	{
		return;
	}

	const float S = Canvas->ClipY / FMath::Max(Style.ReferenceHeight, 1.0f);
	const float R = Style.DialRadius * S;
	const float T = Style.DialThickness * S;
	const float Pad = Style.DialPadding * S;
	const float BoxW = Style.BandBoxWidth * S;
	const float BoxH = Style.BandBoxHeight * S;
	const float BoxGap = Style.BandBoxGap * S;
	const float DotR = Style.CountDotRadius * S;
	const float DotStep = Style.CountDotSpacing * S;
	const float Margin = Style.SafeMargin * S;
	const float SmallScale = Style.SmallTextScale * S;

	// Layout, bottom up: band boxes, the arc's flat side, the arc, the count dots.
	const float RowW = BoxW * 3.0f + BoxGap * 2.0f;
	const float PanelW = FMath::Max(R * 2.0f + T, RowW) + Pad * 2.0f;
	const float PanelRight = Canvas->ClipX - Margin;
	const float PanelBottom = Canvas->ClipY - Margin;
	const float CenterX = PanelRight - PanelW * 0.5f;
	const float BoxTop = PanelBottom - Pad - BoxH;
	const FVector2D ArcCenter(CenterX, BoxTop - Style.BandRowGap * S);
	const float ArcTop = ArcCenter.Y - R - T * 0.5f;
	const float DotY = ArcTop - Style.CountRowGap * S - DotR;
	const float PanelTop = DotY - DotR - Pad;

	// Count text (rebuilt only when it changes; Reset keeps the buffer).
	if (Input.LockedSignals != ShownLocked || Input.TotalSignals != ShownTotal)
	{
		ShownLocked = Input.LockedSignals;
		ShownTotal = Input.TotalSignals;
		CountText.Reset();
		CountText.AppendInt(ShownLocked);
		CountText.AppendChar(TEXT('/'));
		CountText.AppendInt(ShownTotal);
	}
	const int32 Speed = FMath::Max(0, FMath::RoundToInt(Input.SpeedKmh));
	if (Speed != ShownSpeed)
	{
		ShownSpeed = Speed;
		SpeedText.Reset();
		SpeedText.AppendInt(Speed);
	}

	float CountW = 0.0f;
	float CountH = 0.0f;
	Hud.GetTextSize(CountText, CountW, CountH, SmallFont, SmallScale);
	const int32 Dots = FMath::Max(Input.TotalSignals, 0);
	const float DotsW = Dots > 0 ? (Dots - 1) * DotStep + DotR * 2.0f : 0.0f;
	const float CountGap = DotR * 2.0f;
	const float GroupLeft = CenterX - (DotsW + CountGap + CountW) * 0.5f;

	// Fills: panel, band boxes, filled count dots.
	Fill.Reset();
	Fill.AddRect(FVector2D(PanelRight - PanelW, PanelTop), FVector2D(PanelW, PanelBottom - PanelTop), Style.PanelColor);

	const float RowLeft = CenterX - RowW * 0.5f;
	const float Pulse = Style.MatchPulseHz > 0.0f ? 0.8f + 0.2f * FMath::Sin(Input.TimeSeconds * 2.0f * PI * Style.MatchPulseHz) : 1.0f;
	bool bMatched[3] = { false, false, false };
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const bool bCurrent = Input.CurrentBand == BandSlots[Index];
		if (!bCurrent)
		{
			continue;
		}
		bMatched[Index] = Input.RequiredBand == BandSlots[Index];
		FLinearColor BoxColor = bMatched[Index] ? Style.PrimaryColor : Style.SecondaryColor;
		if (bMatched[Index])
		{
			BoxColor.A *= Pulse;
		}
		Fill.AddRect(FVector2D(RowLeft + Index * (BoxW + BoxGap), BoxTop), FVector2D(BoxW, BoxH), BoxColor);
	}

	for (int32 Index = 0; Index < Dots; ++Index)
	{
		if (Index < Input.LockedSignals)
		{
			Fill.AddDisc(FVector2D(GroupLeft + DotR + Index * DotStep, DotY), DotR, DotSegments, Style.PrimaryColor);
		}
	}
	Fill.Draw(Canvas);

	// Arc: track, speed fill, notches.
	const float Fraction = FMath::Clamp(Input.SpeedKmh / FMath::Max(Style.DialMaxKmh, 1.0f), 0.0f, 1.0f);
	const int32 Filled = FMath::RoundToInt(Fraction * ArcSegments);
	FLinearColor Track = Style.SecondaryColor;
	Track.A *= Style.DialTrackAlpha;
	for (int32 Step = 0; Step < ArcSegments; ++Step)
	{
		const float A0 = PI + PI * Step / ArcSegments;
		const float A1 = PI + PI * (Step + 1) / ArcSegments;
		Canvas->K2_DrawLine(OnArc(ArcCenter, R, A0), OnArc(ArcCenter, R, A1), T, Step < Filled ? Style.PrimaryColor : Track);
	}
	const int32 Ticks = FMath::Max(1, FMath::RoundToInt(Style.DialMaxKmh / FMath::Max(Style.DialTickStepKmh, 1.0f)));
	const float TickOuter = R - T * 0.5f - TickInsetPixels * S;
	for (int32 Tick = 0; Tick <= Ticks; ++Tick)
	{
		const bool bMajor = Tick % FMath::Max(Style.DialMajorTickEvery, 1) == 0;
		const float Length = Style.DialTickLength * S * (bMajor ? 1.0f : MinorTickShare);
		const float Angle = PI + PI * Tick / Ticks;
		Canvas->K2_DrawLine(OnArc(ArcCenter, TickOuter, Angle), OnArc(ArcCenter, TickOuter - Length, Angle), FMath::Max(1.0f, 1.5f * S),
			bMajor ? Style.PrimaryColor : Style.SecondaryColor);
	}

	// Band frames: the required band bright, the others pale.
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const bool bRequired = Input.RequiredBand == BandSlots[Index];
		DrawFrame(Canvas, FVector2D(RowLeft + Index * (BoxW + BoxGap), BoxTop), FVector2D(BoxW, BoxH),
			bRequired ? 2.0f * S : FMath::Max(1.0f, S), bRequired ? Style.PrimaryColor : Style.SecondaryColor);
	}

	// Empty count dots as rings.
	for (int32 Index = Input.LockedSignals; Index < Dots; ++Index)
	{
		const FVector2D Center(GroupLeft + DotR + Index * DotStep, DotY);
		FVector2D Previous = Center + FVector2D(DotR, 0.0f);
		for (int32 Step = 1; Step <= DotSegments; ++Step)
		{
			const FVector2D Next = OnArc(Center, DotR, 2.0f * PI * Step / DotSegments);
			Canvas->K2_DrawLine(Previous, Next, FMath::Max(1.0f, 1.2f * S), Style.SecondaryColor);
			Previous = Next;
		}
	}

	// Text: speed, unit, band labels, count.
	float W = 0.0f;
	float H = 0.0f;
	const float SpeedScale = Style.SpeedTextScale * S;
	Hud.GetTextSize(SpeedText, W, H, BigFont, SpeedScale);
	const float SpeedY = ArcCenter.Y - R * 0.5f - H * 0.5f;
	Hud.DrawText(SpeedText, Style.TextColor, CenterX - W * 0.5f, SpeedY, BigFont, SpeedScale, false);
	const float SpeedBottom = SpeedY + H;
	Hud.GetTextSize(UnitText, W, H, SmallFont, SmallScale);
	FLinearColor UnitColor = Style.PrimaryColor;
	UnitColor.A *= 0.7f;
	Hud.DrawText(UnitText, UnitColor, CenterX - W * 0.5f, SpeedBottom, SmallFont, SmallScale, false);

	const float LabelScale = SmallScale * 0.85f;
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const bool bCurrent = Input.CurrentBand == BandSlots[Index];
		FLinearColor LabelColor = bMatched[Index] ? Style.PanelColor : (bCurrent ? Style.TextColor : Style.PrimaryColor);
		LabelColor.A = bMatched[Index] ? 1.0f : (bCurrent ? 1.0f : 0.7f);
		Hud.GetTextSize(BandNames[Index], W, H, SmallFont, LabelScale);
		const float BoxX = RowLeft + Index * (BoxW + BoxGap);
		Hud.DrawText(BandNames[Index], LabelColor, BoxX + (BoxW - W) * 0.5f, BoxTop + (BoxH - H) * 0.5f, SmallFont, LabelScale, false);
	}

	Hud.DrawText(CountText, Style.PrimaryColor, GroupLeft + DotsW + CountGap, DotY - CountH * 0.5f, SmallFont, SmallScale, false);
}
