// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSLampLightPool.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/LightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace DSLampPool
{
	constexpr float CentimetersPerMeter = 100.0f;
}

UDSLampLightPool::UDSLampLightPool()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	SetMobility(EComponentMobility::Movable);
}

void UDSLampLightPool::SetLampPoints(const TArray<FVector>& WorldPoints)
{
	LampPoints = WorldPoints;
	SecondsUntilUpdate = 0.0f;
}

void UDSLampLightPool::Configure(int32 LightCount, const FDSLampLightLook& InLook)
{
	Look = InLook;
	const int32 Wanted = FMath::Max(0, LightCount);

	while (Lights.Num() > Wanted)
	{
		if (USpotLightComponent* Extra = Lights.Pop())
		{
			Extra->DestroyComponent();
		}
	}

	AActor* Owner = GetOwner();
	while (Lights.Num() < Wanted && Owner != nullptr)
	{
		USpotLightComponent* Light = NewObject<USpotLightComponent>(Owner, NAME_None, RF_Transient);
		if (Light == nullptr)
		{
			break;
		}
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetupAttachment(this);
		Light->SetCastShadows(false);
		Light->SetVisibility(false);
		Light->RegisterComponent();
		// Straight down. Spot lights shine along +X.
		Light->SetWorldRotation(FRotator(-90.0f, 0.0f, 0.0f));
		Lights.Add(Light);
	}

	for (USpotLightComponent* Light : Lights)
	{
		ApplyLookTo(Light);
	}
	SecondsUntilUpdate = 0.0f;
}

void UDSLampLightPool::ApplyLookTo(USpotLightComponent* Light) const
{
	if (Light == nullptr)
	{
		return;
	}
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetLightColor(Look.Color);
	Light->SetAttenuationRadius(Look.RadiusMeters * DSLampPool::CentimetersPerMeter);
	Light->SetOuterConeAngle(Look.OuterConeDegrees);
	Light->SetInnerConeAngle(FMath::Min(Look.InnerConeDegrees, Look.OuterConeDegrees));
}

void UDSLampLightPool::OnUnregister()
{
	for (USpotLightComponent* Light : Lights)
	{
		if (IsValid(Light))
		{
			Light->DestroyComponent();
		}
	}
	Lights.Reset();
	Super::OnUnregister();
}

void UDSLampLightPool::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	SecondsUntilUpdate -= DeltaTime;
	if (SecondsUntilUpdate > 0.0f)
	{
		return;
	}
	SecondsUntilUpdate = FMath::Max(Look.UpdateSeconds, 0.02f);
	AssignNearest();
}

bool UDSLampLightPool::GetViewLocation(FVector& OutLocation) const
{
	const UWorld* World = GetWorld();
	APlayerController* Controller = World != nullptr ? World->GetFirstPlayerController() : nullptr;
	if (Controller == nullptr)
	{
		return false;
	}
	if (Controller->PlayerCameraManager != nullptr)
	{
		OutLocation = Controller->PlayerCameraManager->GetCameraLocation();
		return true;
	}
	if (const APawn* Pawn = Controller->GetPawn())
	{
		OutLocation = Pawn->GetActorLocation();
		return true;
	}
	return false;
}

void UDSLampLightPool::AssignNearest()
{
	FVector View;
	if (Lights.Num() == 0 || LampPoints.Num() == 0 || !GetViewLocation(View))
	{
		for (USpotLightComponent* Light : Lights)
		{
			if (Light != nullptr)
			{
				Light->SetVisibility(false);
			}
		}
		return;
	}

	TArray<TPair<float, int32>> Ranked;
	Ranked.Reserve(LampPoints.Num());
	for (int32 Index = 0; Index < LampPoints.Num(); ++Index)
	{
		Ranked.Emplace(FVector::DistSquared(View, LampPoints[Index]), Index);
	}
	Ranked.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key < B.Key; });

	// The first lamp left without a light sets where the others fade, so a hand-over happens at zero.
	const bool bHasCutoff = Ranked.Num() > Lights.Num();
	const float CutoffCm = bHasCutoff ? FMath::Sqrt(Ranked[Lights.Num()].Key) : 0.0f;
	const float FadeCm = FMath::Max(Look.FadeMeters * DSLampPool::CentimetersPerMeter, 1.0f);

	for (int32 Slot = 0; Slot < Lights.Num(); ++Slot)
	{
		USpotLightComponent* Light = Lights[Slot];
		if (Light == nullptr)
		{
			continue;
		}
		if (!Ranked.IsValidIndex(Slot))
		{
			Light->SetVisibility(false);
			continue;
		}

		const float DistanceCm = FMath::Sqrt(Ranked[Slot].Key);
		const float Fade = bHasCutoff ? FMath::Clamp((CutoffCm - DistanceCm) / FadeCm, 0.0f, 1.0f) : 1.0f;
		Light->SetWorldLocation(LampPoints[Ranked[Slot].Value]);
		Light->SetIntensity(Look.IntensityCandelas * Fade);
		Light->SetVisibility(Fade > KINDA_SMALL_NUMBER);
	}
}
