// Copyright Epic Games, Inc. All Rights Reserved.

#include "DriftSignalGameMode.h"
#include "DriftSignalPlayerController.h"
#include "DSHUD.h"

ADriftSignalGameMode::ADriftSignalGameMode()
{
	PlayerControllerClass = ADriftSignalPlayerController::StaticClass();
	HUDClass = ADSHUD::StaticClass();
}
