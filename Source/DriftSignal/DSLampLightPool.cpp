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
	ResetSlots();
	SecondsUntilUpdate = 0.0f;
}

void UDSLampLightPool::ResetSlots()
{
	SlotLamp.Init(INDEX_NONE, Lights.Num());
	SlotWanted.Init(false, Lights.Num());
	SlotLevel.Init(0.0f, Lights.Num());
	SlotDistanceFade.Init(1.0f, Lights.Num());
	for (USpotLightComponent* Light : Lights)
	{
		if (Light != nullptr)
		{
			Light->SetVisibility(false);
		}
	}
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
	ResetSlots();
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
	if (SecondsUntilUpdate <= 0.0f)
	{
		SecondsUntilUpdate = FMath::Max(Look.UpdateSeconds, 0.02f);
		AssignNearest();
	}
	StepFades(DeltaTime);
}

void UDSLampLightPool::StepFades(float DeltaTime)
{
	const float Rate = Look.FadeSeconds > KINDA_SMALL_NUMBER ? DeltaTime / Look.FadeSeconds : 1.0f;
	for (int32 Slot = 0; Slot < Lights.Num() && Slot < SlotLamp.Num(); ++Slot)
	{
		USpotLightComponent* Light = Lights[Slot];
		if (Light == nullptr)
		{
			continue;
		}
		const bool bOn = SlotLamp[Slot] != INDEX_NONE && SlotWanted[Slot];
		SlotLevel[Slot] = FMath::Clamp(SlotLevel[Slot] + (bOn ? Rate : -Rate), 0.0f, 1.0f);
		if (SlotLevel[Slot] <= 0.0f && !bOn)
		{
			// Fully dark: free the light so the next update can hand it to a wanted lamp.
			SlotLamp[Slot] = INDEX_NONE;
		}
		const float Level = SlotLevel[Slot] * SlotDistanceFade[Slot];
		// Smoothstep so the start and end of a fade are gentle.
		const float Eased = Level * Level * (3.0f - 2.0f * Level);
		Light->SetIntensity(Look.IntensityCandelas * Eased);
		Light->SetVisibility(Eased > KINDA_SMALL_NUMBER);
	}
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
	if (SlotLamp.Num() != Lights.Num())
	{
		ResetSlots();
	}

	FVector View;
	if (Lights.Num() == 0 || LampPoints.Num() == 0 || !GetViewLocation(View))
	{
		for (int32 Slot = 0; Slot < SlotWanted.Num(); ++Slot)
		{
			SlotWanted[Slot] = false;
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

	// Wanted lamps: the nearest Lights.Num(). Lamps close to the first one left out are dimmed by distance too.
	const int32 WantedCount = FMath::Min(Lights.Num(), Ranked.Num());
	const bool bHasCutoff = Ranked.Num() > Lights.Num();
	const float CutoffCm = bHasCutoff ? FMath::Sqrt(Ranked[Lights.Num()].Key) : 0.0f;
	const float FadeCm = FMath::Max(Look.FadeMeters * DSLampPool::CentimetersPerMeter, 1.0f);
	TMap<int32, float> WantedFade;
	for (int32 Rank = 0; Rank < WantedCount; ++Rank)
	{
		const float DistanceCm = FMath::Sqrt(Ranked[Rank].Key);
		WantedFade.Add(Ranked[Rank].Value, bHasCutoff ? FMath::Clamp((CutoffCm - DistanceCm) / FadeCm, 0.0f, 1.0f) : 1.0f);
	}

	// Lights already on a wanted lamp keep it. The rest fade out (StepFades frees them at zero).
	TSet<int32> Covered;
	for (int32 Slot = 0; Slot < Lights.Num(); ++Slot)
	{
		const int32 Lamp = SlotLamp[Slot];
		const float* Fade = Lamp != INDEX_NONE ? WantedFade.Find(Lamp) : nullptr;
		SlotWanted[Slot] = Fade != nullptr;
		if (Fade != nullptr)
		{
			SlotDistanceFade[Slot] = *Fade;
			Covered.Add(Lamp);
		}
	}

	// Free lights go to wanted lamps nobody covers yet, nearest first, starting dark.
	int32 Slot = 0;
	for (int32 Rank = 0; Rank < WantedCount; ++Rank)
	{
		const int32 Lamp = Ranked[Rank].Value;
		if (Covered.Contains(Lamp))
		{
			continue;
		}
		while (Slot < Lights.Num() && SlotLamp[Slot] != INDEX_NONE)
		{
			++Slot;
		}
		if (Slot >= Lights.Num())
		{
			break;
		}
		SlotLamp[Slot] = Lamp;
		SlotWanted[Slot] = true;
		SlotLevel[Slot] = 0.0f;
		SlotDistanceFade[Slot] = WantedFade[Lamp];
		if (Lights[Slot] != nullptr)
		{
			Lights[Slot]->SetWorldLocation(LampPoints[Lamp]);
		}
		Covered.Add(Lamp);
	}
}
