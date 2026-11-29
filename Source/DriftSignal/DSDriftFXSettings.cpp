// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSDriftFXSettings.h"
#include "ChaosVehicleWheel.h"
#include "ChaosWheeledVehicleMovementComponent.h"

void DSDriftFX::FindRearWheels(UChaosWheeledVehicleMovementComponent& Movement, TArray<int32>& OutIndices)
{
	OutIndices.Reset();
	for (int32 Index = 0; Index < Movement.Wheels.Num(); ++Index)
	{
		if (Movement.Wheels[Index] != nullptr && Movement.Wheels[Index]->GetAxleType() == EAxleType::Rear)
		{
			OutIndices.Add(Index);
		}
	}
	if (OutIndices.Num() == 0)
	{
		for (int32 Index = FMath::Max(0, Movement.Wheels.Num() - 2); Index < Movement.Wheels.Num(); ++Index)
		{
			OutIndices.Add(Index);
		}
	}
}
