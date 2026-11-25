// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSHUDSonar.h"
#include "DSGrayboxBuilder.h"
#include "DSHUDStyle.h"
#include "DSSignalData.h"
#include "DSSignalSubsystem.h"
#include "DSSignalZone.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"

namespace
{
	constexpr float CmPerMeter = 100.0f;
	constexpr int32 DiscSegments = 40;
	constexpr int32 RimSegments = 48;
	constexpr int32 PingSegments = 16;
	constexpr int32 SweepSlices = 12;
	constexpr float LabelRoundMeters = 10.0f;
	/** Spreads the pings of different signals so they do not pulse together. */
	constexpr float PingPhaseSpread = 0.37f;

	/** Clips segment A-B to the circle (Center, Radius). False when nothing is inside. */
	bool ClipToCircle(FVector2D& A, FVector2D& B, const FVector2D& Center, float Radius)
	{
		const FVector2D D = B - A;
		const FVector2D F = A - Center;
		const float QA = FVector2D::DotProduct(D, D);
		if (QA < KINDA_SMALL_NUMBER)
		{
			return false;
		}
		const float QB = 2.0f * FVector2D::DotProduct(F, D);
		const float QC = FVector2D::DotProduct(F, F) - Radius * Radius;
		const float Disc = QB * QB - 4.0f * QA * QC;
		if (Disc <= 0.0f)
		{
			return false;
		}
		const float Root = FMath::Sqrt(Disc);
		const float Lo = FMath::Max(0.0f, (-QB - Root) / (2.0f * QA));
		const float Hi = FMath::Min(1.0f, (-QB + Root) / (2.0f * QA));
		if (Lo >= Hi)
		{
			return false;
		}
		const FVector2D Start = A;
		A = Start + D * Lo;
		B = Start + D * Hi;
		return true;
	}

	void DrawClipped(UCanvas* Canvas, FVector2D A, FVector2D B, const FVector2D& Center, float Radius, float Thickness, const FLinearColor& Color)
	{
		if (ClipToCircle(A, B, Center, Radius))
		{
			Canvas->K2_DrawLine(A, B, Thickness, Color);
		}
	}

	FLinearColor WithAlpha(FLinearColor Color, float Alpha)
	{
		Color.A *= Alpha;
		return Color;
	}
}

void FDSHUDSonar::Build(UWorld* World)
{
	Roads.Reset();
	Buildings.Reset();
	if (World == nullptr)
	{
		return;
	}

	for (TActorIterator<ADSGrayboxBuilder> It(World); It; ++It)
	{
		const ADSGrayboxBuilder* Builder = *It;
		const FTransform ToWorld = Builder->GetActorTransform();
		auto Flat = [&ToWorld](const FVector& Meters)
		{
			const FVector WorldMeters = ToWorld.TransformPosition(Meters * CmPerMeter) / CmPerMeter;
			return FVector2D(WorldMeters.X, WorldMeters.Y);
		};

		Roads.Reserve(Roads.Num() + Builder->Roads.Num());
		for (const FDSGrayboxRoad& Road : Builder->Roads)
		{
			FRoad& Out = Roads.AddDefaulted_GetRef();
			Out.A = Flat(Road.StartMeters);
			Out.B = Flat(Road.EndMeters);
			Out.WidthMeters = Road.WidthMeters;
		}

		for (const FDSGrayboxBox& Box : Builder->Boxes)
		{
			if (Box.Part != EDSGrayboxPart::Building)
			{
				continue;
			}
			const FVector Half = Box.SizeMeters * 0.5f;
			const FRotator Yaw(0.0f, Box.Rotation.Yaw, 0.0f);
			const FVector Local[4] = {
				FVector(-Half.X, -Half.Y, 0.0f), FVector(Half.X, -Half.Y, 0.0f),
				FVector(Half.X, Half.Y, 0.0f), FVector(-Half.X, Half.Y, 0.0f) };
			FBuilding& Out = Buildings.AddDefaulted_GetRef();
			for (int32 Index = 0; Index < 4; ++Index)
			{
				Out.Corners[Index] = Flat(Box.CenterMeters + Yaw.RotateVector(Local[Index]));
			}
		}
	}
}

void FDSHUDSonar::Draw(AHUD& Hud, UCanvas* Canvas, const UDSHUDStyle& Style, const APawn* Car, const UDSSignalSubsystem* Signals, float TimeSeconds)
{
	UFont* Font = UEngine::GetSmallFont();
	if (Canvas == nullptr || Car == nullptr || Font == nullptr)
	{
		return;
	}

	const float S = Canvas->ClipY / FMath::Max(Style.ReferenceHeight, 1.0f);
	const float R = Style.SonarRadius * S;
	const float Margin = Style.SafeMargin * S;
	const FVector2D Center(Margin + R, Canvas->ClipY - Margin - R);
	const float PixelsPerMeter = R / FMath::Max(Style.SonarRangeMeters, 1.0f);

	// World meters to the map: the car's forward is up, its right is right.
	const FVector CarCm = Car->GetActorLocation();
	const FVector2D CarM(CarCm.X / CmPerMeter, CarCm.Y / CmPerMeter);
	const float Yaw = FMath::DegreesToRadians(Car->GetActorRotation().Yaw);
	const float C = FMath::Cos(Yaw);
	const float Sn = FMath::Sin(Yaw);
	auto ToMap = [&](const FVector2D& Meters)
	{
		const FVector2D D = Meters - CarM;
		const float Forward = C * D.X + Sn * D.Y;
		const float Right = -Sn * D.X + C * D.Y;
		return Center + FVector2D(Right, -Forward) * PixelsPerMeter;
	};

	// Back: disc and the building footprints that are fully inside.
	Back.Reset();
	Back.AddDisc(Center, R, DiscSegments, Style.PanelColor);
	const FLinearColor BuildingFill = WithAlpha(Style.SecondaryColor, Style.BuildingFillAlpha / FMath::Max(Style.SecondaryColor.A, 0.01f));
	const float RadiusSq = R * R;
	for (const FBuilding& Building : Buildings)
	{
		FVector2D P[4];
		bool bInside = true;
		for (int32 Index = 0; Index < 4; ++Index)
		{
			P[Index] = ToMap(Building.Corners[Index]);
			bInside &= FVector2D::DistSquared(P[Index], Center) <= RadiusSq;
		}
		if (bInside)
		{
			Back.AddQuad(P[0], P[1], P[2], P[3], BuildingFill);
		}
	}
	Back.Draw(Canvas);

	// Lines: roads and building edges clipped to the disc, then the rim.
	const float LineThin = FMath::Max(1.0f, S);
	for (const FRoad& Road : Roads)
	{
		const float Thickness = FMath::Max(Style.RoadMinThickness * S, Road.WidthMeters * PixelsPerMeter * Style.RoadWidthShare);
		DrawClipped(Canvas, ToMap(Road.A), ToMap(Road.B), Center, R, Thickness, Style.SecondaryColor);
	}
	for (const FBuilding& Building : Buildings)
	{
		for (int32 Index = 0; Index < 4; ++Index)
		{
			DrawClipped(Canvas, ToMap(Building.Corners[Index]), ToMap(Building.Corners[(Index + 1) % 4]), Center, R, LineThin, Style.SecondaryColor);
		}
	}
	{
		FVector2D Previous = Center + FVector2D(R, 0.0f);
		for (int32 Step = 1; Step <= RimSegments; ++Step)
		{
			const float Angle = 2.0f * PI * Step / RimSegments;
			const FVector2D Next = Center + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * R;
			Canvas->K2_DrawLine(Previous, Next, FMath::Max(1.0f, 1.5f * S), Style.SecondaryColor);
			Previous = Next;
		}
	}

	// Front: sweep, signals, car.
	Front.Reset();
	{
		const float Lead = 2.0f * PI * FMath::Frac(TimeSeconds / Style.SweepSeconds) - 0.5f * PI;
		const float Width = FMath::DegreesToRadians(Style.SweepWidthDegrees);
		for (int32 Slice = 0; Slice < SweepSlices; ++Slice)
		{
			const float T0 = static_cast<float>(Slice) / SweepSlices;
			const float T1 = static_cast<float>(Slice + 1) / SweepSlices;
			const float A0 = Lead - Width * T0;
			const float A1 = Lead - Width * T1;
			const FLinearColor Outer0 = WithAlpha(Style.PrimaryColor, Style.SweepAlpha * (1.0f - T0));
			const FLinearColor Outer1 = WithAlpha(Style.PrimaryColor, Style.SweepAlpha * (1.0f - T1));
			const FLinearColor Inner = WithAlpha(Style.PrimaryColor, Style.SweepAlpha * 0.35f * (1.0f - T0));
			Front.AddTriangle(Center,
				Center + FVector2D(FMath::Cos(A0), FMath::Sin(A0)) * R,
				Center + FVector2D(FMath::Cos(A1), FMath::Sin(A1)) * R,
				Inner, Outer0, Outer1);
		}
	}

	const float Dot = Style.SignalDotSize * S;
	const float Arrow = Style.EdgeArrowSize * S;
	const ADSSignalZone* Nearest = nullptr;
	float NearestMeters = TNumericLimits<float>::Max();
	const int32 ZoneCount = Signals != nullptr ? Signals->GetRegisteredZoneCount() : 0;
	for (int32 Index = 0; Index < ZoneCount; ++Index)
	{
		const ADSSignalZone* Zone = Signals->GetRegisteredZone(Index);
		if (Zone == nullptr)
		{
			continue;
		}
		const bool bLocked = Zone->IsLocked();
		const bool bWeak = !bLocked && Zone->IsSignalTooWeak();
		const FLinearColor Color = bLocked ? Style.LockedColor : WithAlpha(Style.PrimaryColor, bWeak ? Style.WeakSignalAlpha : 1.0f);

		const FVector ZoneCm = Zone->GetActorLocation();
		const FVector2D ZoneM(ZoneCm.X / CmPerMeter, ZoneCm.Y / CmPerMeter);
		if (!bLocked && !bWeak)
		{
			const float Meters = FVector2D::Distance(ZoneM, CarM);
			if (Meters < NearestMeters)
			{
				NearestMeters = Meters;
				Nearest = Zone;
			}
		}

		const FVector2D P = ToMap(ZoneM);
		const FVector2D Offset = P - Center;
		const float Distance = Offset.Size();
		if (Distance <= R - Dot)
		{
			const FVector2D Half(Dot * 0.5f);
			Front.AddRect(P - Half, FVector2D(Dot), Color);
		}
		else
		{
			const FVector2D Dir = Offset / FMath::Max(Distance, KINDA_SMALL_NUMBER);
			const FVector2D Side(-Dir.Y, Dir.X);
			const FVector2D Base = Center + Dir * (R - Arrow * 1.4f);
			Front.AddTriangle(Base + Dir * Arrow, Base - Dir * Arrow * 0.5f + Side * Arrow * 0.7f, Base - Dir * Arrow * 0.5f - Side * Arrow * 0.7f, Color);
		}
	}

	{
		const float A = Style.CarArrowSize * S;
		const FVector2D Tip = Center + FVector2D(0.0f, -A);
		const FVector2D Left = Center + FVector2D(-0.65f * A, 0.75f * A);
		const FVector2D Right = Center + FVector2D(0.65f * A, 0.75f * A);
		const FVector2D Notch = Center + FVector2D(0.0f, 0.3f * A);
		Front.AddTriangle(Tip, Left, Notch, Style.TextColor);
		Front.AddTriangle(Tip, Notch, Right, Style.TextColor);
	}
	Front.Draw(Canvas);

	// Ping rings on open signals in range.
	for (int32 Index = 0; Index < ZoneCount; ++Index)
	{
		const ADSSignalZone* Zone = Signals->GetRegisteredZone(Index);
		if (Zone == nullptr || Zone->IsLocked() || Zone->IsSignalTooWeak())
		{
			continue;
		}
		const FVector ZoneCm = Zone->GetActorLocation();
		const FVector2D P = ToMap(FVector2D(ZoneCm.X / CmPerMeter, ZoneCm.Y / CmPerMeter));
		if (FVector2D::Distance(P, Center) > R - Dot)
		{
			continue;
		}
		const float Phase = FMath::Frac(TimeSeconds / Style.PingSeconds + Index * PingPhaseSpread);
		const float Radius = Dot * 0.5f + Style.PingGrowPixels * S * Phase;
		const FLinearColor Ring = WithAlpha(Style.PrimaryColor, 1.0f - Phase);
		FVector2D Previous = P + FVector2D(Radius, 0.0f);
		for (int32 Step = 1; Step <= PingSegments; ++Step)
		{
			const float Angle = 2.0f * PI * Step / PingSegments;
			const FVector2D Next = P + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius;
			Canvas->K2_DrawLine(Previous, Next, FMath::Max(1.0f, 1.5f * S), Ring);
			Previous = Next;
		}
	}

	// Nearest open signal: name and distance, right of the map.
	if (Nearest == nullptr)
	{
		return;
	}
	if (LabelZone.Get() != Nearest)
	{
		LabelZone = Nearest;
		LabelName = Nearest->SignalData != nullptr ? Nearest->SignalData->DisplayName.ToString().ToUpper() : FString();
		LabelMeters = -1;
	}
	const int32 Rounded = FMath::RoundToInt(NearestMeters / LabelRoundMeters) * static_cast<int32>(LabelRoundMeters);
	if (Rounded != LabelMeters)
	{
		LabelMeters = Rounded;
		Label.Reset();
		Label.Append(LabelName);
		Label.Append(TEXT("  "));
		Label.AppendInt(Rounded);
		Label.Append(TEXT(" m"));
	}
	float W = 0.0f;
	float H = 0.0f;
	const float Scale = Style.LabelTextScale * S;
	Hud.GetTextSize(Label, W, H, Font, Scale);
	Hud.DrawText(Label, Style.PrimaryColor, Center.X + R + Style.LabelGap * S, Center.Y - H * 0.5f, Font, Scale, false);
}
