// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DSHUD.generated.h"

/**
 * Canvas radio HUD. No widget asset. Bands stay up while driving.
 * A signal zone adds the required-band outline, the waveform, and the name.
 */
UCLASS()
class ADSHUD : public AHUD
{
	GENERATED_BODY()

public:

	virtual void DrawHUD() override;

private:

	float LockMessageEndsAt = -1.0f;
	float DriftFlashEndsAt = -1.0f;
	bool bSawLocked = false;
	bool bSawDrifting = false;
};
