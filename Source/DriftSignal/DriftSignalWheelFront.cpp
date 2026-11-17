// Copyright Epic Games, Inc. All Rights Reserved.

#include "DriftSignalWheelFront.h"
#include "UObject/ConstructorHelpers.h"

UDriftSignalWheelFront::UDriftSignalWheelFront()
{
	AxleType = EAxleType::Front;
	bAffectedBySteering = true;
	MaxSteerAngle = 40.f;
}