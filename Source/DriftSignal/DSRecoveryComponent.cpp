// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSRecoveryComponent.h"
#include "DSGrayboxBuilder.h"
#include "DSVehiclePawn.h"
#include "DSVehicleTuning.h"
#include "DriftSignal.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PrimitiveComponent.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"

namespace DSRecovery
{
	constexpr float Cm = 100.0f;
	constexpr float CmPerSecondToKmh = 0.036f;
}

UDSRecoveryComponent::UDSRecoveryComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

ADSVehiclePawn* UDSRecoveryComponent::GetVehicle() const
{
	return Cast<ADSVehiclePawn>(GetOwner());
}

const UDSVehicleTuning& UDSRecoveryComponent::GetTuning() const
{
	const ADSVehiclePawn* Vehicle = GetVehicle();
	return (Vehicle != nullptr && Vehicle->Tuning != nullptr) ? *Vehicle->Tuning : *GetDefault<UDSVehicleTuning>();
}

void UDSRecoveryComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const ADSVehiclePawn* Vehicle = GetVehicle();
	const UDSVehicleTuning& T = GetTuning();
	if (Vehicle == nullptr || !T.bAutoRecover)
	{
		return;
	}
	if (GraceSeconds > 0.0f)
	{
		GraceSeconds -= DeltaTime;
		FlippedSeconds = 0.0f;
		FallenSeconds = 0.0f;
		return;
	}

	const float UpDot = FVector::DotProduct(Vehicle->GetActorUpVector(), FVector::UpVector);
	const float SpeedKmh = Vehicle->GetVelocity().Size() * DSRecovery::CmPerSecondToKmh;
	FlippedSeconds = (UpDot < T.FlipUpDot && SpeedKmh < T.FlipMaxSpeedKmh) ? FlippedSeconds + DeltaTime : 0.0f;
	FallenSeconds = Vehicle->GetActorLocation().Z < T.FallBelowZMeters * DSRecovery::Cm ? FallenSeconds + DeltaTime : 0.0f;

	if (FallenSeconds >= T.FallSeconds)
	{
		RespawnNow(TEXT("fell into the sea or off the map"));
	}
	else if (FlippedSeconds >= T.FlipSeconds)
	{
		RespawnNow(TEXT("flipped"));
	}
}

bool UDSRecoveryComponent::FindRespawn(const ADSVehiclePawn& Vehicle, FVector& OutLocation, FRotator& OutRotation)
{
	const FVector From = Vehicle.GetActorLocation();
	if (!Builder.IsValid())
	{
		for (TActorIterator<ADSGrayboxBuilder> It(GetWorld()); It; ++It)
		{
			Builder = *It;
			break;
		}
	}

	FVector Point;
	FVector Direction;
	if (Builder.IsValid() && Builder->FindNearestRoadPoint(From, Point, Direction))
	{
		// Face along the road, the way that is closer to where the car was heading.
		FVector Flat = Direction.GetSafeNormal2D();
		if (FVector::DotProduct(Flat, Vehicle.GetActorForwardVector().GetSafeNormal2D()) < 0.0f)
		{
			Flat = -Flat;
		}
		OutLocation = Point + FVector(0.0f, 0.0f, GetTuning().RespawnLiftMeters * DSRecovery::Cm);
		OutRotation = FRotator(0.0f, Flat.Rotation().Yaw, 0.0f);
		return true;
	}

	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		OutLocation = It->GetActorLocation();
		OutRotation = FRotator(0.0f, It->GetActorRotation().Yaw, 0.0f);
		return true;
	}
	return false;
}

void UDSRecoveryComponent::RespawnNow(const TCHAR* Reason)
{
	ADSVehiclePawn* Vehicle = GetVehicle();
	if (Vehicle == nullptr)
	{
		return;
	}

	FVector Location;
	FRotator Rotation;
	if (!FindRespawn(*Vehicle, Location, Rotation))
	{
		// No road and no player start: stand the car up where it is.
		Location = Vehicle->GetActorLocation() + FVector(0.0f, 0.0f, GetTuning().RespawnLiftMeters * DSRecovery::Cm);
		Rotation = FRotator(0.0f, Vehicle->GetActorRotation().Yaw, 0.0f);
	}

	Vehicle->SetActorLocationAndRotation(Location, Rotation, false, nullptr, ETeleportType::TeleportPhysics);
	if (UPrimitiveComponent* Body = Cast<UPrimitiveComponent>(Vehicle->GetRootComponent()))
	{
		Body->SetPhysicsLinearVelocity(FVector::ZeroVector);
		Body->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
	}
	if (UChaosWheeledVehicleMovementComponent* Movement = Vehicle->GetChaosVehicleMovement())
	{
		Movement->SetThrottleInput(0.0f);
		Movement->SetBrakeInput(0.0f);
		Movement->SetSteeringInput(0.0f);
		Movement->SetHandbrakeInput(false);
	}

	const UDSVehicleTuning& T = GetTuning();
	if (T.RespawnFadeSeconds > 0.0f)
	{
		if (const APlayerController* Controller = Cast<APlayerController>(Vehicle->GetController()))
		{
			if (Controller->PlayerCameraManager != nullptr)
			{
				Controller->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, T.RespawnFadeSeconds, FLinearColor::Black);
			}
		}
	}

	GraceSeconds = T.RespawnGraceSeconds;
	FlippedSeconds = 0.0f;
	FallenSeconds = 0.0f;
	UE_LOG(LogDriftSignal, Log, TEXT("Respawn (%s) at %s."), Reason, *Location.ToCompactString());
}
