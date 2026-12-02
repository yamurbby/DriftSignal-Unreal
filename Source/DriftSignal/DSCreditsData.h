// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DSCreditsData.generated.h"

/** One credit: a small colored heading and the line under it, in the left or right column. */
USTRUCT(BlueprintType)
struct FDSCreditsEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Credits")
	FText Heading;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Credits", meta=(MultiLine=true))
	FText Text;

	/** 0: left column (right-aligned toward the middle), 1: right column (left-aligned from the middle). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Credits", meta=(ClampMin="0", ClampMax="1"))
	int32 Column = 0;
};

/**
 * Credits roll text (DA_Credits). The HUD shows it after the ending in two columns under the logo, rolls it up,
 * and returns to the title. Edit it in the editor; nothing about it is in code except these starting defaults.
 */
UCLASS(BlueprintType)
class UDSCreditsData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:

	UDSCreditsData();

	/** Wide-spaced line under the logo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Credits")
	FText Byline;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Credits")
	TArray<FDSCreditsEntry> Entries;

	/** Last line, centred under the columns. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Credits")
	FText Closing;
};
