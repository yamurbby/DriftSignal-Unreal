// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DriftSignalPawn.h"
#include "DriftSignalSportsCar.generated.h"

/**
 *  Sports car wheeled vehicle implementation
 */
UCLASS(abstract)
class ADriftSignalSportsCar : public ADriftSignalPawn
{
	GENERATED_BODY()
	
public:

	ADriftSignalSportsCar();
};
