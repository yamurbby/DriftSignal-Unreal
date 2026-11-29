// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSSkidMarkComponent.h"
#include "DSDriftComponent.h"
#include "DSDriftFXSettings.h"
#include "DSLookMaterials.h"
#include "DSVehiclePawn.h"
#include "DriftSignal.h"
#include "ChaosVehicleWheel.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace DSSkidMarks
{
	constexpr float CmPerMeter = 100.0f;
	constexpr float CmPerSecondToKmh = 0.036f;
	/** The engine cube is 100 cm on each side. A flat cube is used because the engine plane is one-sided and showed its culled side. */
	constexpr float PlaneSizeCm = 100.0f;
	/** Strips overlap by this much so a curve shows no gaps. */
	constexpr float OverlapCm = 2.0f;
	const TCHAR* PlanePath = TEXT("/Engine/BasicShapes/Cube.Cube");
}

UDSSkidMarkComponent::UDSSkidMarkComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// Wheel contact points are written by the vehicle movement during physics.
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

const UDSDriftFXSettings& UDSSkidMarkComponent::GetSettings() const
{
	return Settings != nullptr ? *Settings : *GetDefault<UDSDriftFXSettings>();
}

void UDSSkidMarkComponent::BeginPlay()
{
	Super::BeginPlay();
	if (Settings == nullptr && DefaultSettings.IsValid())
	{
		Settings = Cast<UDSDriftFXSettings>(DefaultSettings.TryLoad());
	}
	CreateTrails();
}

void UDSSkidMarkComponent::CreateTrails()
{
	ADSVehiclePawn* Vehicle = Cast<ADSVehiclePawn>(GetOwner());
	UChaosWheeledVehicleMovementComponent* Movement = Vehicle != nullptr ? Vehicle->GetChaosVehicleMovement() : nullptr;
	UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, DSSkidMarks::PlanePath);
	if (Movement == nullptr || Plane == nullptr || !GetSettings().bSkidMarks)
	{
		return;
	}

	// Rear wheels by axle type; a car without axle types uses its last two wheels.
	WheelIndices.Reset();
	for (int32 Index = 0; Index < Movement->Wheels.Num(); ++Index)
	{
		if (Movement->Wheels[Index] != nullptr && Movement->Wheels[Index]->GetAxleType() == EAxleType::Rear)
		{
			WheelIndices.Add(Index);
		}
	}
	if (WheelIndices.Num() == 0)
	{
		for (int32 Index = FMath::Max(0, Movement->Wheels.Num() - 2); Index < Movement->Wheels.Num(); ++Index)
		{
			WheelIndices.Add(Index);
		}
	}

	const UDSDriftFXSettings& S = GetSettings();
	UMaterialInterface* Base = DSLook::LoadLitMaterial(DSLook::WetAsphaltPath);
	MarkMaterial = Base != nullptr ? UMaterialInstanceDynamic::Create(Base, this) : nullptr;
	if (MarkMaterial != nullptr)
	{
		MarkMaterial->SetVectorParameterValue(DSLook::BaseColorParam, S.MarkColor);
		MarkMaterial->SetVectorParameterValue(DSLook::EmissiveColorParam, S.MarkColor);
		MarkMaterial->SetScalarParameterValue(DSLook::RoughnessParam, S.MarkRoughness);
	}

	for (int32 Wheel : WheelIndices)
	{
		UInstancedStaticMeshComponent* Trail = NewObject<UInstancedStaticMeshComponent>(Vehicle, NAME_None, RF_Transient);
		Trail->SetMobility(EComponentMobility::Movable);
		Trail->SetUsingAbsoluteLocation(true);
		Trail->SetUsingAbsoluteRotation(true);
		Trail->SetUsingAbsoluteScale(true);
		Trail->SetStaticMesh(Plane);
		if (MarkMaterial != nullptr)
		{
			Trail->SetMaterial(0, MarkMaterial);
		}
		Trail->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Trail->SetCanEverAffectNavigation(false);
		Trail->SetCastShadow(false);
		Trail->SetReceivesDecals(false);
		Trail->RegisterComponent();
		Trail->SetWorldTransform(FTransform::Identity);
		Trails.Add(Trail);
	}
	LastPoints.Init(FVector::ZeroVector, WheelIndices.Num());
	HasLastPoint.Init(false, WheelIndices.Num());
	NextRecycled.Init(0, WheelIndices.Num());
}

bool UDSSkidMarkComponent::AddSegment(int32 TrailIndex, const FVector& From, const FVector& To)
{
	const UDSDriftFXSettings& S = GetSettings();
	const FVector Delta = To - From;
	const float Length = Delta.Size();
	const FRotator Rotation = FRotationMatrix::MakeFromXZ(Delta / Length, FVector::UpVector).Rotator();
	const FVector Scale((Length + DSSkidMarks::OverlapCm) / DSSkidMarks::PlaneSizeCm, S.MarkWidthMeters * DSSkidMarks::CmPerMeter / DSSkidMarks::PlaneSizeCm, S.MarkThicknessCm / DSSkidMarks::PlaneSizeCm);
	const FTransform Strip(Rotation, (From + To) * 0.5f, Scale);

	UInstancedStaticMeshComponent* Trail = Trails[TrailIndex];
	if (Trail->GetInstanceCount() < S.MaxMarksPerWheel)
	{
		Trail->AddInstance(Strip, true);
		return false;
	}
	int32& Next = NextRecycled[TrailIndex];
	Trail->UpdateInstanceTransform(Next, Strip, true, false, true);
	Next = (Next + 1) % S.MaxMarksPerWheel;
	return true;
}

void UDSSkidMarkComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const ADSVehiclePawn* Vehicle = Cast<ADSVehiclePawn>(GetOwner());
	const UChaosWheeledVehicleMovementComponent* Movement = Vehicle != nullptr ? Vehicle->GetChaosVehicleMovement() : nullptr;
	if (Movement == nullptr || Trails.Num() == 0)
	{
		return;
	}

	const UDSDriftFXSettings& S = GetSettings();
	const UDSDriftComponent* Drift = Vehicle->Drift.Get();
	const bool bDrifting = Drift != nullptr && Drift->bIsDrifting;
	const bool bFastEnough = Vehicle->GetVelocity().Size() * DSSkidMarks::CmPerSecondToKmh >= S.MarkMinSpeedKmh;
	const float Step = S.SegmentLengthMeters * DSSkidMarks::CmPerMeter;
	const float MaxGap = S.MaxGapMeters * DSSkidMarks::CmPerMeter;
	const FVector Lift(0.0f, 0.0f, S.MarkLiftCm);

	for (int32 Index = 0; Index < Trails.Num(); ++Index)
	{
		const int32 Wheel = WheelIndices[Index];
		if (Wheel >= Movement->GetNumWheels() || Trails[Index] == nullptr)
		{
			continue;
		}
		const FWheelStatus& State = Movement->GetWheelState(Wheel);
		const bool bEmit = S.bSkidMarks && bFastEnough && State.bInContact && (bDrifting || (S.bMarkWhenSkidding && State.bIsSkidding));
		if (!bEmit)
		{
			HasLastPoint[Index] = false;
			continue;
		}

		const FVector Point = State.ContactPoint + Lift;
		if (!HasLastPoint[Index])
		{
			LastPoints[Index] = Point;
			HasLastPoint[Index] = true;
			continue;
		}
		const float Moved = FVector::Dist(Point, LastPoints[Index]);
		if (Moved > MaxGap)
		{
			LastPoints[Index] = Point;
			continue;
		}
		if (Moved >= Step)
		{
			if (AddSegment(Index, LastPoints[Index], Point))
			{
				Trails[Index]->MarkRenderStateDirty();
			}
			LastPoints[Index] = Point;
		}
	}
}
