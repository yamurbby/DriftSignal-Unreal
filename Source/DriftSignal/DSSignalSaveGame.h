// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "DSSignalSaveGame.generated.h"

/** Locked signal ids. The subsystem writes this with UGameplayStatics::SaveGameToSlot. */
UCLASS()
class UDSSignalSaveGame : public USaveGame
{
	GENERATED_BODY()

public:

	UPROPERTY()
	TArray<FName> LockedSignalIds;
};
