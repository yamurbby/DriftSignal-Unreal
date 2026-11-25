// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSHUDMinimap.h"
#include "DSGrayboxBuilder.h"
#include "DSSignalSubsystem.h"
#include "DSSignalZone.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GlobalRenderResources.h"

namespace
{
	constexpr float CmPerMeter = 100.0f;
	constexpr int32 RingSegments = 20;
	constexpr float BackgroundInsetPixels = 8.0f;
	constexpr float CarTipPixels = 12.0f;
	constexpr float CarTailPixels = 7.0f;
	constexpr float CarHalfWidthPixels = 7.0f;
	constexpr float RingThicknessPixels = 2.0f;
	constexpr float RoadWidthShare = 0.4f;
	constexpr float SignalDotPixels = 5.0f;
	constexpr float WeakSignalAlpha = 0.35f;

	/** World meters to map pixels: rotate, then offset and scale into the map rectangle. */
	struct FMapTransform
	{
		float Cos = 1.0f;
		float Sin = 0.0f;
		FVector2D Min = FVector2D::ZeroVector;
		float Scale = 1.0f;
		FVector2D Origin = FVector2D::ZeroVector;

		FVector2D Rotate(const FVector2D& Meters) const
		{
			return FVector2D(Cos * Meters.X - Sin * Meters.Y, Sin * Meters.X + Cos * Meters.Y);
		}

		FVector2D ToScreen(const FVector& WorldCm) const
		{
			return Origin + (Rotate(FVector2D(WorldCm.X, WorldCm.Y) / CmPerMeter) - Min) * Scale;
		}

		FVector2D Direction(const FVector& WorldDir) const
		{
			return Rotate(FVector2D(WorldDir.X, WorldDir.Y).GetSafeNormal());
		}
	};

	ADSGrayboxBuilder* FindBuilder(UWorld* World)
	{
		static TWeakObjectPtr<ADSGrayboxBuilder> Cached;
		if (Cached.IsValid() && Cached->GetWorld() == World)
		{
			return Cached.Get();
		}
		Cached = nullptr;
		for (TActorIterator<ADSGrayboxBuilder> It(World); It; ++It)
		{
			Cached = *It;
			break;
		}
		return Cached.Get();
	}

	void FillTriangle(UCanvas* Canvas, const FVector2D& A, const FVector2D& B, const FVector2D& C, const FLinearColor& Color)
	{
		FCanvasTriangleItem Item(A, B, C, GWhiteTexture);
		Item.SetColor(Color);
		Item.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Item);
	}

	void FillQuad(UCanvas* Canvas, const FVector2D Corners[4], const FLinearColor& Color)
	{
		FillTriangle(Canvas, Corners[0], Corners[1], Corners[2], Color);
		FillTriangle(Canvas, Corners[0], Corners[2], Corners[3], Color);
	}

	/** A layout box (meters, builder-local, yaw only) as a filled quad. */
	void DrawBox(UCanvas* Canvas, const FMapTransform& Map, const FTransform& BuilderToWorld, const FDSGrayboxBox& Box, const FLinearColor& Color)
	{
		const FVector Half = Box.SizeMeters * 0.5f;
		const FVector Local[4] = {
			FVector(-Half.X, -Half.Y, 0.0f), FVector(Half.X, -Half.Y, 0.0f),
			FVector(Half.X, Half.Y, 0.0f), FVector(-Half.X, Half.Y, 0.0f) };
		const FRotator Yaw(0.0f, Box.Rotation.Yaw, 0.0f);
		FVector2D Corners[4];
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const FVector Meters = Box.CenterMeters + Yaw.RotateVector(Local[Index]);
			Corners[Index] = Map.ToScreen(BuilderToWorld.TransformPosition(Meters * CmPerMeter));
		}
		FillQuad(Canvas, Corners, Color);
	}
}

void DSMinimap::Draw(UCanvas* Canvas, UWorld* World, const APawn* Car, const FDSMinimapStyle& Style)
{
	if (Canvas == nullptr || World == nullptr)
	{
		return;
	}
	ADSGrayboxBuilder* Builder = FindBuilder(World);
	if (Builder == nullptr)
	{
		return;
	}
	const UDSSignalSubsystem* Signals = World->GetSubsystem<UDSSignalSubsystem>();
	const FTransform BuilderToWorld = Builder->GetActorTransform();

	FMapTransform Map;
	const float Radians = FMath::DegreesToRadians(Style.RotationDegrees);
	Map.Cos = FMath::Cos(Radians);
	Map.Sin = FMath::Sin(Radians);

	// Bounds: every road end and every signal ring, in rotated meters.
	FBox2D Bounds(ForceInit);
	auto AddWorld = [&Map, &Bounds](const FVector& WorldCm, float RadiusMeters)
	{
		const FVector2D P = Map.Rotate(FVector2D(WorldCm.X, WorldCm.Y) / CmPerMeter);
		Bounds += P - FVector2D(RadiusMeters);
		Bounds += P + FVector2D(RadiusMeters);
	};
	for (const FDSGrayboxRoad& Road : Builder->Roads)
	{
		AddWorld(BuilderToWorld.TransformPosition(Road.StartMeters * CmPerMeter), Road.WidthMeters * 0.5f);
		AddWorld(BuilderToWorld.TransformPosition(Road.EndMeters * CmPerMeter), Road.WidthMeters * 0.5f);
	}
	const int32 ZoneCount = Signals != nullptr ? Signals->GetRegisteredZoneCount() : 0;
	for (int32 Index = 0; Index < ZoneCount; ++Index)
	{
		if (const ADSSignalZone* Zone = Signals->GetRegisteredZone(Index))
		{
			AddWorld(Zone->GetActorLocation(), Zone->Radius / CmPerMeter);
		}
	}
	if (!Bounds.bIsValid)
	{
		return;
	}
	Bounds = Bounds.ExpandBy(Style.PaddingMeters);

	const FVector2D Extent = Bounds.GetSize();
	Map.Scale = Style.SizePixels / FMath::Max(Extent.X, Extent.Y);
	const FVector2D SizePixels = Extent * Map.Scale;
	Map.Min = Bounds.Min;
	Map.Origin = FVector2D(Style.MarginPixels + BackgroundInsetPixels, Canvas->SizeY - Style.MarginPixels - BackgroundInsetPixels - SizePixels.Y);

	// Panel
	{
		const FVector2D TopLeft = Map.Origin - FVector2D(BackgroundInsetPixels);
		const FVector2D Size = SizePixels + FVector2D(BackgroundInsetPixels * 2.0f);
		const FVector2D Corners[4] = { TopLeft, TopLeft + FVector2D(Size.X, 0.0f), TopLeft + Size, TopLeft + FVector2D(0.0f, Size.Y) };
		FillQuad(Canvas, Corners, Style.Panel);
	}

	// Buildings, then roads on top.
	for (const FDSGrayboxBox& Box : Builder->Boxes)
	{
		if (Box.Part == EDSGrayboxPart::Building)
		{
			DrawBox(Canvas, Map, BuilderToWorld, Box, Style.Building);
		}
	}
	for (const FDSGrayboxRoad& Road : Builder->Roads)
	{
		const FVector2D A = Map.ToScreen(BuilderToWorld.TransformPosition(Road.StartMeters * CmPerMeter));
		const FVector2D B = Map.ToScreen(BuilderToWorld.TransformPosition(Road.EndMeters * CmPerMeter));
		Canvas->K2_DrawLine(A, B, FMath::Max(2.0f, Road.WidthMeters * Map.Scale * RoadWidthShare), Style.Road);
	}

	// Signals: open rings in the signal color, locked in the locked color, a too-weak last transmission faded.
	for (int32 Index = 0; Index < ZoneCount; ++Index)
	{
		const ADSSignalZone* Zone = Signals->GetRegisteredZone(Index);
		if (Zone == nullptr)
		{
			continue;
		}
		FLinearColor Color = Zone->IsLocked() ? Style.LockedSignal : Style.OpenSignal;
		if (Zone->IsSignalTooWeak())
		{
			Color.A *= WeakSignalAlpha;
		}
		const FVector2D Center = Map.ToScreen(Zone->GetActorLocation());
		const float RadiusPixels = Zone->Radius / CmPerMeter * Map.Scale;
		FVector2D Previous = Center + FVector2D(RadiusPixels, 0.0f);
		for (int32 Step = 1; Step <= RingSegments; ++Step)
		{
			const float Angle = 2.0f * PI * Step / RingSegments;
			const FVector2D Next = Center + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * RadiusPixels;
			Canvas->K2_DrawLine(Previous, Next, RingThicknessPixels, Color);
			Previous = Next;
		}
		const FVector2D Half(SignalDotPixels * 0.5f);
		const FVector2D Dot[4] = { Center - Half, Center + FVector2D(Half.X, -Half.Y), Center + Half, Center + FVector2D(-Half.X, Half.Y) };
		FillQuad(Canvas, Dot, Color);
	}

	// Car
	if (Car != nullptr)
	{
		const FVector2D Position = Map.ToScreen(Car->GetActorLocation());
		const FVector2D Forward = Map.Direction(Car->GetActorForwardVector());
		const FVector2D Side(-Forward.Y, Forward.X);
		FillTriangle(Canvas,
			Position + Forward * CarTipPixels,
			Position - Forward * CarTailPixels + Side * CarHalfWidthPixels,
			Position - Forward * CarTailPixels - Side * CarHalfWidthPixels,
			Style.Car);
	}
}
