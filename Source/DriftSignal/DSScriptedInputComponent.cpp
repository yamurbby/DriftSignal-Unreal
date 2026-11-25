// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSScriptedInputComponent.h"
#include "ChaosVehicleMovementComponent.h"
#include "WheeledVehiclePawn.h"
#include "DriftSignal.h"

UDSScriptedInputComponent::UDSScriptedInputComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UDSScriptedInputComponent::Play(const TArray<FDSScriptedInputStep>& InSteps)
{
	Steps = InSteps;
	StepIndex = Steps.Num() > 0 ? 0 : INDEX_NONE;
	StepTime = 0.0f;
	SetComponentTickEnabled(IsPlaying());
	if (IsPlaying())
	{
		const FDSScriptedInputStep& First = Steps[0];
		Apply(First.Throttle, First.Steering, First.bHandbrake);
	}
	UE_LOG(LogDriftSignal, Log, TEXT("ds.Drive playing %d step(s)."), Steps.Num());
}

void UDSScriptedInputComponent::Stop()
{
	const bool bWasPlaying = IsPlaying();
	Steps.Reset();
	StepIndex = INDEX_NONE;
	StepTime = 0.0f;
	SetComponentTickEnabled(false);
	Apply(0.0f, 0.0f, false);
	if (bWasPlaying)
	{
		UE_LOG(LogDriftSignal, Log, TEXT("ds.Drive finished; inputs zeroed."));
	}
}

void UDSScriptedInputComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!IsPlaying())
	{
		SetComponentTickEnabled(false);
		return;
	}

	StepTime += DeltaTime;
	while (IsPlaying() && StepTime >= Steps[StepIndex].Seconds)
	{
		StepTime -= Steps[StepIndex].Seconds;
		++StepIndex;
	}
	if (!IsPlaying())
	{
		Stop();
		return;
	}

	// Set every frame, so a stray key event cannot leave the car in a different state mid-step.
	const FDSScriptedInputStep& Step = Steps[StepIndex];
	const float Steering = Step.HoldBand != EDSDriftBand::None ? HoldSteering(Step.HoldBand) : Step.Steering;
	Apply(Step.Throttle, Steering, Step.bHandbrake);
}

float UDSScriptedInputComponent::HoldSteering(EDSDriftBand Target) const
{
	const UDSDriftComponent* Drift = GetOwner() != nullptr ? GetOwner()->FindComponentByClass<UDSDriftComponent>() : nullptr;
	if (Drift == nullptr || !Drift->bIsDrifting || Drift->bIsSpinning)
	{
		return 0.0f;
	}
	// Same sign as the slip is counter-steer (see UDSDriftAssistComponent::IsCounterSteer).
	const float Counter = Drift->SlipAngleDegrees >= 0.0f ? 1.0f : -1.0f;
	// Drifting with no band means past the deep band.
	const uint8 Current = Drift->CurrentBand == EDSDriftBand::None ? static_cast<uint8>(EDSDriftBand::Deep) + 1 : static_cast<uint8>(Drift->CurrentBand);
	const uint8 Wanted = static_cast<uint8>(Target);
	if (Current > Wanted)
	{
		return Counter;
	}
	if (Current < Wanted)
	{
		return -Counter;
	}
	return 0.0f;
}

UChaosVehicleMovementComponent* UDSScriptedInputComponent::FindMovement() const
{
	const AWheeledVehiclePawn* Vehicle = Cast<AWheeledVehiclePawn>(GetOwner());
	return Vehicle != nullptr ? Vehicle->GetVehicleMovementComponent() : nullptr;
}

void UDSScriptedInputComponent::Apply(float Throttle, float Steering, bool bHandbrake) const
{
	UChaosVehicleMovementComponent* Movement = FindMovement();
	if (Movement == nullptr)
	{
		return;
	}
	Movement->SetThrottleInput(FMath::Clamp(Throttle, 0.0f, 1.0f));
	Movement->SetBrakeInput(0.0f);
	Movement->SetSteeringInput(FMath::Clamp(Steering, -1.0f, 1.0f));
	Movement->SetHandbrakeInput(bHandbrake);
}
