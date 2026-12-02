// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "GlobalRenderResources.h"

/**
 * A reusable list of colored triangles drawn with one canvas item. Reset keeps the array capacity,
 * so after the first frames adding triangles does not allocate. Each vertex carries its own color.
 */
class FDSHUDCanvasBatch
{
public:

	void Reset()
	{
		if (Item.IsValid())
		{
			Item->TriangleList.Reset();
		}
	}

	void AddTriangle(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FLinearColor& ColorA, const FLinearColor& ColorB, const FLinearColor& ColorC)
	{
		EnsureItem();
		FCanvasUVTri& Tri = Item->TriangleList.AddDefaulted_GetRef();
		Tri.V0_Pos = A;
		Tri.V1_Pos = B;
		Tri.V2_Pos = C;
		Tri.V0_Color = ColorA;
		Tri.V1_Color = ColorB;
		Tri.V2_Color = ColorC;
	}

	void AddTriangle(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FLinearColor& Color)
	{
		AddTriangle(A, B, C, Color, Color, Color);
	}

	void AddQuad(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FVector2D& D, const FLinearColor& Color)
	{
		AddTriangle(A, B, C, Color);
		AddTriangle(A, C, D, Color);
	}

	void AddRect(const FVector2D& TopLeft, const FVector2D& Size, const FLinearColor& Color)
	{
		AddQuad(TopLeft, TopLeft + FVector2D(Size.X, 0.0f), TopLeft + Size, TopLeft + FVector2D(0.0f, Size.Y), Color);
	}

	/** Filled rectangle with rounded corners: a cross of three rects plus a quarter fan in each corner. */
	void AddRoundedRect(const FVector2D& TopLeft, const FVector2D& Size, float Radius, const FLinearColor& Color, int32 CornerSegments = 4)
	{
		const float R = FMath::Clamp(Radius, 0.0f, FMath::Min(Size.X, Size.Y) * 0.5f);
		if (R <= 0.0f)
		{
			AddRect(TopLeft, Size, Color);
			return;
		}
		AddRect(TopLeft + FVector2D(R, 0.0f), FVector2D(Size.X - 2.0f * R, Size.Y), Color);
		AddRect(TopLeft + FVector2D(0.0f, R), FVector2D(R, Size.Y - 2.0f * R), Color);
		AddRect(TopLeft + FVector2D(Size.X - R, R), FVector2D(R, Size.Y - 2.0f * R), Color);
		const FVector2D Centers[4] = {
			TopLeft + FVector2D(R, R),
			TopLeft + FVector2D(Size.X - R, R),
			TopLeft + FVector2D(Size.X - R, Size.Y - R),
			TopLeft + FVector2D(R, Size.Y - R)
		};
		const float StartAngles[4] = { PI, 1.5f * PI, 0.0f, 0.5f * PI };
		for (int32 Corner = 0; Corner < 4; ++Corner)
		{
			FVector2D Previous = Centers[Corner] + FVector2D(FMath::Cos(StartAngles[Corner]), FMath::Sin(StartAngles[Corner])) * R;
			for (int32 Step = 1; Step <= CornerSegments; ++Step)
			{
				const float Angle = StartAngles[Corner] + 0.5f * PI * Step / CornerSegments;
				const FVector2D Next = Centers[Corner] + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * R;
				AddTriangle(Centers[Corner], Previous, Next, Color);
				Previous = Next;
			}
		}
	}

	/** Filled circle as a triangle fan. */
	void AddDisc(const FVector2D& Center, float Radius, int32 Segments, const FLinearColor& Color)
	{
		FVector2D Previous = Center + FVector2D(Radius, 0.0f);
		for (int32 Step = 1; Step <= Segments; ++Step)
		{
			const float Angle = 2.0f * PI * Step / Segments;
			const FVector2D Next = Center + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius;
			AddTriangle(Center, Previous, Next, Color);
			Previous = Next;
		}
	}

	void Draw(UCanvas* Canvas)
	{
		if (Canvas != nullptr && Item.IsValid() && Item->TriangleList.Num() > 0)
		{
			Item->Texture = GWhiteTexture;
			Canvas->DrawItem(*Item);
		}
	}

private:

	TUniquePtr<FCanvasTriangleItem> Item;

	void EnsureItem()
	{
		if (!Item.IsValid())
		{
			Item = MakeUnique<FCanvasTriangleItem>(FVector2D::ZeroVector, FVector2D::ZeroVector, FVector2D::ZeroVector, GWhiteTexture);
			Item->BlendMode = SE_BLEND_Translucent;
			Item->TriangleList.Reset();
			Item->TriangleList.Reserve(512);
		}
	}
};
