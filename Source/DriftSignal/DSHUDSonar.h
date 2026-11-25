// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DSHUDCanvasBatch.h"

class AHUD;
class APawn;
class UCanvas;
class UWorld;
class UDSHUDStyle;
class UDSSignalSubsystem;
class ADSSignalZone;

/**
 * Bottom-left round sonar map. The car sits in the middle pointing up and the map turns with it. Roads and buildings
 * come from ADSGrayboxBuilder and are collected once (Build). Open signals show a dot with a slow ping ring, locked
 * ones a plain blue dot, a too-weak last transmission is faded, and signals out of range sit on the rim as arrows.
 * A translucent sweep turns once every SweepSeconds. The nearest open signal's name and distance sit to the right.
 */
class FDSHUDSonar
{
public:

	/** Collects road center lines and building footprints in world meters. Call once when play begins. */
	void Build(UWorld* World);

	void Draw(AHUD& Hud, UCanvas* Canvas, const UDSHUDStyle& Style, const APawn* Car, const UDSSignalSubsystem* Signals, float TimeSeconds);

private:

	struct FRoad
	{
		FVector2D A;
		FVector2D B;
		float WidthMeters = 0.0f;
	};

	struct FBuilding
	{
		FVector2D Corners[4];
	};

	TArray<FRoad> Roads;
	TArray<FBuilding> Buildings;

	FDSHUDCanvasBatch Back;
	FDSHUDCanvasBatch Front;

	/** Label cache: rebuilt only when the nearest signal or its rounded distance changes. */
	TWeakObjectPtr<const ADSSignalZone> LabelZone;
	FString LabelName;
	FString Label;
	int32 LabelMeters = -1;
};
