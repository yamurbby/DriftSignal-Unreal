// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSVehicleTuning.h"

UDSVehicleTuning::UDSVehicleTuning()
{
	ShallowBand.MinAngleDegrees = 8.0f;
	ShallowBand.MaxAngleDegrees = 22.0f;
	MidBand.MinAngleDegrees = 22.0f;
	MidBand.MaxAngleDegrees = 40.0f;
	DeepBand.MinAngleDegrees = 40.0f;
	DeepBand.MaxAngleDegrees = 65.0f;
}
