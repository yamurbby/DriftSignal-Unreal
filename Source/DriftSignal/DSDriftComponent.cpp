// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSDriftComponent.h"
#include "DSVehiclePawn.h"
#include "DSVehicleTuning.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarDSDriftDebug(
	TEXT("ds.DriftDebug"),
	1,
	TEXT("Temporary drift readout. 0 hides it, 1 shows slip angle, speed, drifting, and band."),
	ECVF_Default);

namespace DSDrift
{
	/** 1 km/h = 100000/3600 cm/s. Display and tuning use km/h; the actor velocity is cm/s. */
	constexpr float CmPerSecPerKmh = 100000.0f / 3600.0f;

	/** Bump this whenever UDSDriftComponent behavior changes, so the on-screen line shows which build is running. */
	const TCHAR* DebugBuildTag = TEXT("v3");

	bool AngleInBand(const FDSDriftAngleBand& Band, float AbsoluteAngleDegrees, float PaddingDegrees)
	{
		if (Band.MinAngleDegrees > Band.MaxAngleDegrees)
		{
			return false;
		}

		return AbsoluteAngleDegrees >= Band.MinAngleDegrees - PaddingDegrees
			&& AbsoluteAngleDegrees <= Band.MaxAngleDegrees + PaddingDegrees;
	}

	const TCHAR* BandName(EDSDriftBand Band)
	{
		switch (Band)
		{
		case EDSDriftBand::Shallow: return TEXT("SHALLOW");
		case EDSDriftBand::Mid: return TEXT("MID");
		case EDSDriftBand::Deep: return TEXT("DEEP");
		default: return TEXT("None");
		}
	}
}

UDSDriftComponent::UDSDriftComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UDSDriftComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const ADSVehiclePawn* Vehicle = Cast<ADSVehiclePawn>(GetOwner());
	const UDSVehicleTuning* Tuning = Vehicle != nullptr ? Vehicle->Tuning.Get() : nullptr;
	AActor* Owner = GetOwner();
	if (Vehicle == nullptr || Tuning == nullptr || Owner == nullptr)
	{
		ClearState();
		DrawDebug();
		return;
	}

	const FVector Velocity = Owner->GetVelocity();
	const FVector HorizontalVelocity(Velocity.X, Velocity.Y, 0.0f);
	SpeedKmh = HorizontalVelocity.Size() / DSDrift::CmPerSecPerKmh;

	SlipAngleDegrees = 0.0f;
	if (!HorizontalVelocity.IsNearlyZero())
	{
		FVector Forward = Owner->GetActorForwardVector();
		Forward.Z = 0.0f;
		if (!Forward.IsNearlyZero())
		{
			const FVector VelocityDirection = HorizontalVelocity.GetSafeNormal();
			Forward = Forward.GetSafeNormal();
			const float Dot = FMath::Clamp(FVector::DotProduct(Forward, VelocityDirection), -1.0f, 1.0f);
			const float AbsoluteDegrees = FMath::RadiansToDegrees(FMath::Acos(Dot));
			const float Side = FVector::CrossProduct(Forward, VelocityDirection).Z;
			SlipAngleDegrees = FMath::IsNearlyZero(Side) ? AbsoluteDegrees : AbsoluteDegrees * FMath::Sign(Side);
		}
	}

	const float AbsoluteAngle = FMath::Abs(SlipAngleDegrees);

	// Dot of the ground-plane directions is negative when velocity points behind the nose.
	// Straight reverse is about 180 degrees, which is that case. A normal drift stays under 90.
	bool bMovingBackward = false;
	if (!HorizontalVelocity.IsNearlyZero())
	{
		FVector Forward = Owner->GetActorForwardVector();
		Forward.Z = 0.0f;
		if (!Forward.IsNearlyZero())
		{
			bMovingBackward = FVector::DotProduct(Forward, HorizontalVelocity) < 0.0f;
		}
	}

	// SetTargetGear documents -1 as reverse, 0 as neutral, and 1+ as forward.
	// GetCurrentGear lags the request, so a targeted reverse gear counts too.
	bool bReverseGear = false;
	if (const UChaosVehicleMovementComponent* Movement = Vehicle->GetChaosVehicleMovement().Get())
	{
		bReverseGear = Movement->GetCurrentGear() < 0 || Movement->GetTargetGear() < 0;
	}

	bIsSpinning = AbsoluteAngle > Tuning->DriftSpinAngleDegrees;
	const bool bCanDrift = !bMovingBackward && !bReverseGear && !bIsSpinning;

	const bool bWasDrifting = bIsDrifting;
	if (!bCanDrift)
	{
		bIsDrifting = false;
	}
	else if (bIsDrifting)
	{
		bIsDrifting = SpeedKmh >= Tuning->DriftExitSpeedKmh && AbsoluteAngle >= Tuning->DriftExitAngleDegrees;
	}
	else
	{
		bIsDrifting = SpeedKmh >= Tuning->DriftEnterSpeedKmh && AbsoluteAngle >= Tuning->DriftEnterAngleDegrees;
	}

	const EDSDriftBand PreviousBand = CurrentBand;
	CurrentBand = bIsDrifting ? SelectBand(AbsoluteAngle, Tuning) : EDSDriftBand::None;

	if (bIsDrifting != bWasDrifting)
	{
		if (bIsDrifting)
		{
			OnDriftStarted.Broadcast();
		}
		else
		{
			OnDriftEnded.Broadcast();
		}
	}

	if (CurrentBand != PreviousBand)
	{
		OnDriftBandChanged.Broadcast(CurrentBand);
	}

	DrawDebug();
}

void UDSDriftComponent::ClearState()
{
	const bool bWasDrifting = bIsDrifting;
	const EDSDriftBand PreviousBand = CurrentBand;

	SlipAngleDegrees = 0.0f;
	SpeedKmh = 0.0f;
	bIsDrifting = false;
	bIsSpinning = false;
	CurrentBand = EDSDriftBand::None;

	if (bWasDrifting)
	{
		OnDriftEnded.Broadcast();
	}
	if (PreviousBand != EDSDriftBand::None)
	{
		OnDriftBandChanged.Broadcast(EDSDriftBand::None);
	}
}

EDSDriftBand UDSDriftComponent::SelectBand(float AbsoluteAngleDegrees, const UDSVehicleTuning* Tuning) const
{
	const float Padding = FMath::Max(0.0f, Tuning->DriftBandHysteresisDegrees);
	const FDSDriftAngleBand* HeldBand = nullptr;
	switch (CurrentBand)
	{
	case EDSDriftBand::Shallow: HeldBand = &Tuning->ShallowBand; break;
	case EDSDriftBand::Mid: HeldBand = &Tuning->MidBand; break;
	case EDSDriftBand::Deep: HeldBand = &Tuning->DeepBand; break;
	default: break;
	}

	if (HeldBand != nullptr && DSDrift::AngleInBand(*HeldBand, AbsoluteAngleDegrees, Padding))
	{
		return CurrentBand;
	}

	if (DSDrift::AngleInBand(Tuning->DeepBand, AbsoluteAngleDegrees, 0.0f))
	{
		return EDSDriftBand::Deep;
	}
	if (DSDrift::AngleInBand(Tuning->MidBand, AbsoluteAngleDegrees, 0.0f))
	{
		return EDSDriftBand::Mid;
	}
	if (DSDrift::AngleInBand(Tuning->ShallowBand, AbsoluteAngleDegrees, 0.0f))
	{
		return EDSDriftBand::Shallow;
	}
	return EDSDriftBand::None;
}

void UDSDriftComponent::DrawDebug() const
{
	if (GEngine == nullptr || CVarDSDriftDebug.GetValueOnGameThread() == 0)
	{
		return;
	}

	const ADSVehiclePawn* Vehicle = Cast<ADSVehiclePawn>(GetOwner());
	const UDSVehicleTuning* Tuning = Vehicle != nullptr ? Vehicle->Tuning.Get() : nullptr;
	const TCHAR* TuningText = Tuning != nullptr ? TEXT("") : TEXT("  no tuning");
	const TCHAR* StateText = bIsDrifting ? TEXT("DRIFT") : (bIsSpinning ? TEXT("SPIN") : TEXT("grip"));
	const bool bOverBand = Tuning != nullptr && FMath::Abs(SlipAngleDegrees) > Tuning->DeepBand.MaxAngleDegrees;
	const TCHAR* BandText = bOverBand ? TEXT("OVER") : DSDrift::BandName(CurrentBand);
	const FString Message = FString::Printf(
		TEXT("DS %s  slip %+.1f deg   %.0f km/h   %s   %s%s    (ds.DriftDebug 0 hides this)"),
		DSDrift::DebugBuildTag,
		SlipAngleDegrees,
		SpeedKmh,
		StateText,
		BandText,
		TuningText);

	GEngine->AddOnScreenDebugMessage(0xD51F7, 0.0f, FColor::Cyan, Message);
}
