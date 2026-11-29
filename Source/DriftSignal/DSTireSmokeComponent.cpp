// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSTireSmokeComponent.h"
#include "DSDriftComponent.h"
#include "DSDriftFXSettings.h"
#include "DSLookMaterials.h"
#include "DSVehiclePawn.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace DSTireSmoke
{
	constexpr float CmPerMeter = 100.0f;
	constexpr float CmPerSecondToKmh = 0.036f;
	/** The engine plane is 100 x 100 cm. Its material is two-sided, so the facing does not matter. */
	constexpr float QuadSizeCm = 100.0f;
	/** A dead puff is shrunk to this scale and left at the car, so it draws nothing and keeps the bounds small. */
	constexpr float HiddenScale = 0.0001f;
	const TCHAR* QuadPath = TEXT("/Engine/BasicShapes/Plane.Plane");
	const FName OpacityParam(TEXT("Opacity"));
}

UDSTireSmokeComponent::UDSTireSmokeComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

const UDSDriftFXSettings& UDSTireSmokeComponent::GetSettings() const
{
	return Settings != nullptr ? *Settings : *GetDefault<UDSDriftFXSettings>();
}

void UDSTireSmokeComponent::BeginPlay()
{
	Super::BeginPlay();
	if (Settings == nullptr && DefaultSettings.IsValid())
	{
		Settings = Cast<UDSDriftFXSettings>(DefaultSettings.TryLoad());
	}

	const UDSDriftFXSettings& S = GetSettings();
	ADSVehiclePawn* Vehicle = Cast<ADSVehiclePawn>(GetOwner());
	UChaosWheeledVehicleMovementComponent* Movement = Vehicle != nullptr ? Vehicle->GetChaosVehicleMovement() : nullptr;
	UStaticMesh* Quad = LoadObject<UStaticMesh>(nullptr, DSTireSmoke::QuadPath);
	UMaterialInterface* Base = S.SmokeMaterial.LoadSynchronous();
	if (!S.bSmoke || Movement == nullptr || Quad == nullptr || Base == nullptr)
	{
		return;
	}

	DSDriftFX::FindRearWheels(*Movement, WheelIndices);
	SpawnCredit.Init(0.0f, WheelIndices.Num());
	Random.Initialize(GetUniqueID());

	SmokeMaterial = UMaterialInstanceDynamic::Create(Base, this);
	SmokeMaterial->SetVectorParameterValue(DSLook::BaseColorParam, S.SmokeColor);
	SmokeMaterial->SetScalarParameterValue(DSTireSmoke::OpacityParam, S.SmokeOpacity);

	Puffs = NewObject<UInstancedStaticMeshComponent>(Vehicle, NAME_None, RF_Transient);
	Puffs->SetMobility(EComponentMobility::Movable);
	Puffs->SetUsingAbsoluteLocation(true);
	Puffs->SetUsingAbsoluteRotation(true);
	Puffs->SetUsingAbsoluteScale(true);
	Puffs->SetStaticMesh(Quad);
	Puffs->SetMaterial(0, SmokeMaterial);
	Puffs->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Puffs->SetCanEverAffectNavigation(false);
	Puffs->SetCastShadow(false);
	Puffs->SetReceivesDecals(false);
	Puffs->SetNumCustomDataFloats(1);
	Puffs->RegisterComponent();
	Puffs->SetWorldTransform(FTransform::Identity);

	// The whole pool exists from the start, hidden; later frames only move it.
	Pool.SetNum(S.MaxPuffs);
	Transforms.Init(FTransform(FQuat::Identity, Vehicle->GetActorLocation(), FVector(DSTireSmoke::HiddenScale)), S.MaxPuffs);
	for (const FTransform& Hidden : Transforms)
	{
		const int32 Index = Puffs->AddInstance(Hidden, true);
		Puffs->SetCustomDataValue(Index, 0, 0.0f, false);
	}
}

void UDSTireSmokeComponent::Spawn(const FVector& Position, const FVector& CarVelocity)
{
	const UDSDriftFXSettings& S = GetSettings();
	FPuff& Puff = Pool[NextPuff];
	NextPuff = (NextPuff + 1) % Pool.Num();
	FVector Spread = Random.GetUnitVector() * (S.PuffSpreadSpeed * DSTireSmoke::CmPerMeter);
	Spread.Z = FMath::Abs(Spread.Z);
	Puff.Position = Position;
	Puff.Velocity = CarVelocity * S.PuffInheritVelocity + Spread;
	Puff.Age = 0.0f;
	Puff.bAlive = true;
}

void UDSTireSmokeComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const ADSVehiclePawn* Vehicle = Cast<ADSVehiclePawn>(GetOwner());
	const UChaosWheeledVehicleMovementComponent* Movement = Vehicle != nullptr ? Vehicle->GetChaosVehicleMovement() : nullptr;
	if (Puffs == nullptr || Movement == nullptr || Pool.Num() == 0)
	{
		return;
	}
	const UDSDriftFXSettings& S = GetSettings();

	// Spawn from the rear wheels while drifting.
	const FVector CarVelocity = Vehicle->GetVelocity();
	const UDSDriftComponent* Drift = Vehicle->Drift.Get();
	const bool bEmit = S.bSmoke && Drift != nullptr && Drift->bIsDrifting
		&& CarVelocity.Size() * DSTireSmoke::CmPerSecondToKmh >= S.SmokeMinSpeedKmh;
	const FVector Up(0.0f, 0.0f, S.PuffSpawnHeightMeters * DSTireSmoke::CmPerMeter);
	for (int32 Index = 0; Index < WheelIndices.Num(); ++Index)
	{
		const int32 Wheel = WheelIndices[Index];
		const bool bWheelEmits = bEmit && Wheel < Movement->GetNumWheels() && Movement->GetWheelState(Wheel).bInContact;
		if (!bWheelEmits)
		{
			SpawnCredit[Index] = 0.0f;
			continue;
		}
		SpawnCredit[Index] += S.PuffsPerSecondPerWheel * DeltaTime;
		while (SpawnCredit[Index] >= 1.0f)
		{
			SpawnCredit[Index] -= 1.0f;
			Spawn(Movement->GetWheelState(Wheel).ContactPoint + Up, CarVelocity);
			bAnyAlive = true;
		}
	}
	if (!bAnyAlive)
	{
		return;
	}

	// Move, grow, fade, and face the camera.
	FVector Camera = Vehicle->GetActorLocation();
	if (const APlayerController* Controller = Cast<APlayerController>(Vehicle->GetController()))
	{
		if (Controller->PlayerCameraManager != nullptr)
		{
			Camera = Controller->PlayerCameraManager->GetCameraLocation();
		}
	}
	const float Life = FMath::Max(S.PuffLifeSeconds, 0.01f);
	const float Rise = S.PuffRiseSpeed * DSTireSmoke::CmPerMeter;
	const float Damping = FMath::Max(0.0f, 1.0f - S.PuffDrag * DeltaTime);
	bool bStillAlive = false;
	for (int32 Index = 0; Index < Pool.Num(); ++Index)
	{
		FPuff& Puff = Pool[Index];
		float Fade = 0.0f;
		if (Puff.bAlive)
		{
			Puff.Age += DeltaTime;
			Puff.bAlive = Puff.Age < Life;
		}
		if (Puff.bAlive)
		{
			bStillAlive = true;
			Puff.Velocity *= Damping;
			Puff.Position += (Puff.Velocity + FVector(0.0f, 0.0f, Rise)) * DeltaTime;
			const float T = Puff.Age / Life;
			Fade = T < S.PuffFadeInShare ? T / S.PuffFadeInShare : (1.0f - T) / (1.0f - S.PuffFadeInShare);
			const float Grow = 1.0f - (1.0f - T) * (1.0f - T);
			const float SizeCm = FMath::Lerp(S.PuffStartSizeMeters, S.PuffEndSizeMeters, Grow) * DSTireSmoke::CmPerMeter;
			const FRotator Facing = FRotationMatrix::MakeFromZ(Camera - Puff.Position).Rotator();
			Transforms[Index] = FTransform(Facing, Puff.Position, FVector(SizeCm / DSTireSmoke::QuadSizeCm, SizeCm / DSTireSmoke::QuadSizeCm, 1.0f));
		}
		else
		{
			Transforms[Index] = FTransform(FQuat::Identity, Vehicle->GetActorLocation(), FVector(DSTireSmoke::HiddenScale));
		}
		Puffs->SetCustomDataValue(Index, 0, Fade, false);
	}
	Puffs->BatchUpdateInstancesTransforms(0, Transforms, true, true, true);
	bAnyAlive = bStillAlive;
}
