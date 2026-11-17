// Copyright Epic Games, Inc. All Rights Reserved.

#include "DriftSignalWheelRear.h"
#include "UObject/ConstructorHelpers.h"

UDriftSignalWheelRear::UDriftSignalWheelRear()
{
	AxleType = EAxleType::Rear;
	bAffectedByHandbrake = true;
	bAffectedByEngine = true;
}