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
