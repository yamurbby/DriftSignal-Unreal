// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSDistrictDresser.h"
#include "DSDistrictDressing.h"
#include "DSGrayboxBuilder.h"
#include "DriftSignal.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"

namespace DSDress
{
	constexpr float Cm = 100.0f;
	const TCHAR* CubePath = TEXT("/Engine/BasicShapes/Cube.Cube");
	const TCHAR* TilingParam = TEXT("Tiling");
	const TCHAR* MaxRoughnessParam = TEXT("Max Roughness");
	constexpr float TileThicknessMeters = 0.02f;
	// Each surface sits a little higher than the one under it, so they never share a depth.
	constexpr float GroundLift = 0.006f;
	constexpr float RoadLift = 0.02f;
	constexpr float PadLift = 0.034f;
	constexpr float PropRingMarginMeters = 3.0f;
	constexpr float PropCornerInsetMeters = 4.0f;
	constexpr float PuddleDepthCm = 60.0f;

	template <typename T>
	T* LoadIfPresent(const TSoftObjectPtr<T>& Ptr)
	{
		if (Ptr.IsNull())
		{
			return nullptr;
		}
		const FSoftObjectPath& Path = Ptr.ToSoftObjectPath();
		if (!FPackageName::DoesPackageExist(Path.GetLongPackageName()))
		{
			return nullptr;
		}
		return Ptr.LoadSynchronous();
	}

	template <typename T>
	TArray<T*> LoadAll(const TArray<TSoftObjectPtr<T>>& List)
	{
		TArray<T*> Out;
		for (const TSoftObjectPtr<T>& Ptr : List)
		{
			if (T* Loaded = LoadIfPresent(Ptr))
			{
				Out.Add(Loaded);
			}
		}
		return Out;
	}

	uint32 Hash(int32 A, int32 B, int32 C)
	{
		return HashCombine(HashCombine(GetTypeHash(A), GetTypeHash(B)), GetTypeHash(C));
	}

	float Unit(uint32 Value)
	{
		return static_cast<float>(Value % 10000u) / 10000.0f;
	}

	void Hide(ADSGrayboxBuilder& Builder, EDSGrayboxPart Part)
	{
		// Rendering only. The box keeps blocking, so collision never depends on the imported mesh.
		if (UInstancedStaticMeshComponent* Mesh = Builder.GetPartMesh(Part))
		{
			Mesh->SetVisibility(false);
		}
	}
}

UDSDistrictDresser::UDSDistrictDresser()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetMobility(EComponentMobility::Static);
}

bool UDSDistrictDresser::WillReplaceBuildings(const UDSDistrictDressing& Dressing)
{
	return DSDress::LoadIfPresent(Dressing.HallMesh) != nullptr;
}

void UDSDistrictDresser::Clear()
{
	for (UInstancedStaticMeshComponent* Mesh : MeshComponents)
	{
		if (IsValid(Mesh))
		{
			Mesh->DestroyComponent();
		}
	}
	for (UDecalComponent* Decal : Decals)
	{
		if (IsValid(Decal))
		{
			Decal->DestroyComponent();
		}
	}
	if (IsValid(PropCollision))
	{
		PropCollision->DestroyComponent();
	}
	MeshComponents.Reset();
	Decals.Reset();
	SurfaceMaterials.Reset();
	ComponentByAsset.Reset();
	PropCollision = nullptr;
}

void UDSDistrictDresser::Rebuild(ADSGrayboxBuilder& Builder, const UDSDistrictDressing& Dressing)
{
	Clear();

	if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, DSDress::CubePath))
	{
		PropCollision = NewObject<UInstancedStaticMeshComponent>(GetOwner(), NAME_None, RF_Transient);
		PropCollision->SetMobility(EComponentMobility::Static);
		PropCollision->SetupAttachment(this);
		PropCollision->SetStaticMesh(Cube);
		PropCollision->SetVisibility(false);
		PropCollision->SetCastShadow(false);
		PropCollision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		PropCollision->SetCollisionObjectType(ECC_WorldStatic);
		PropCollision->SetCollisionResponseToAllChannels(ECR_Block);
		PropCollision->RegisterComponent();
	}

	DressSurfaces(Builder, Dressing);
	DressBuildings(Builder, Dressing);
	DressContainers(Builder, Dressing);
	DressRails(Builder, Dressing);
	DressPier(Builder, Dressing);
	DressPillars(Builder, Dressing);
	DressStreetLights(Builder, Dressing);
	DressPads(Builder, Dressing);
}

UInstancedStaticMeshComponent* UDSDistrictDresser::GetComponent(UStaticMesh* Mesh, UMaterialInterface* Material, bool bCastShadow)
{
	const TPair<UStaticMesh*, UMaterialInterface*> Key(Mesh, Material);
	if (UInstancedStaticMeshComponent** Found = ComponentByAsset.Find(Key))
	{
		return *Found;
	}

	UInstancedStaticMeshComponent* Component = NewObject<UInstancedStaticMeshComponent>(GetOwner(), NAME_None, RF_Transient);
	Component->SetMobility(EComponentMobility::Static);
	Component->SetupAttachment(this);
	Component->SetStaticMesh(Mesh);
	if (Material != nullptr)
	{
		Component->SetMaterial(0, Material);
	}
	// Collision comes from the hidden graybox boxes and PropCollision.
	Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Component->SetCastShadow(bCastShadow);
	Component->RegisterComponent();

	MeshComponents.Add(Component);
	ComponentByAsset.Add(Key, Component);
	return Component;
}

void UDSDistrictDresser::AddInstance(UStaticMesh* Mesh, UMaterialInterface* Material, const FTransform& LocalCm, bool bCastShadow)
{
	if (Mesh == nullptr)
	{
		return;
	}
	if (UInstancedStaticMeshComponent* Component = GetComponent(Mesh, Material, bCastShadow))
	{
		Component->AddInstance(LocalCm, false);
	}
}

void UDSDistrictDresser::AddCollisionBox(UStaticMesh* Mesh, const FTransform& LocalCm)
{
	if (Mesh == nullptr || PropCollision == nullptr)
	{
		return;
	}
	const FBox MeshBounds = Mesh->GetBoundingBox();
	const FTransform Box(LocalCm.GetRotation(), LocalCm.TransformPosition(MeshBounds.GetCenter()),
		LocalCm.GetScale3D() * MeshBounds.GetSize() / DSDress::Cm);
	PropCollision->AddInstance(Box, false);
}

FTransform UDSDistrictDresser::FitToBox(const UStaticMesh& Mesh, const FDSPartBox& Box, bool bAlignLong)
{
	const FBox MeshBounds = Mesh.GetBoundingBox();
	const FVector Extent = MeshBounds.GetSize().ComponentMax(FVector(1.0f));
	FVector Target = Box.SizeMeters * DSDress::Cm;

	FQuat Rotation = FQuat(Box.Rotation);
	const bool bSwap = bAlignLong && ((Target.X >= Target.Y) != (Extent.X >= Extent.Y));
	if (bSwap)
	{
		Rotation = Rotation * FQuat(FRotator(0.0f, 90.0f, 0.0f));
		Target = FVector(Target.Y, Target.X, Target.Z);
	}

	const FVector Scale = Target / Extent;
	const FVector CenterCm = Box.CenterMeters * DSDress::Cm;
	return FTransform(Rotation, CenterCm - Rotation.RotateVector(MeshBounds.GetCenter() * Scale), Scale);
}

UMaterialInterface* UDSDistrictDresser::MakeSurfaceMaterial(UMaterialInterface* Base, float Tiling, float MaxRoughness)
{
	if (Base == nullptr)
	{
		return nullptr;
	}
	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Base, this);
	if (Material == nullptr)
	{
		return Base;
	}
	// Parameter names from the Fab surface master M_MS_Srf. A name it lacks is ignored.
	Material->SetScalarParameterValue(DSDress::TilingParam, Tiling);
	if (MaxRoughness < 1.0f)
	{
		Material->SetScalarParameterValue(DSDress::MaxRoughnessParam, MaxRoughness);
	}
	SurfaceMaterials.Add(Material);
	return Material;
}

void UDSDistrictDresser::TileSurface(UMaterialInterface* Material, const FVector& CenterMeters, const FVector2D& SizeMeters,
	const FRotator& Rotation, float TileMeters, float LiftMeters)
{
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, DSDress::CubePath);
	if (Cube == nullptr || Material == nullptr || SizeMeters.X <= 0.0f || SizeMeters.Y <= 0.0f)
	{
		return;
	}

	const int32 CountX = FMath::Max(1, FMath::RoundToInt(SizeMeters.X / TileMeters));
	const int32 CountY = FMath::Max(1, FMath::RoundToInt(SizeMeters.Y / TileMeters));
	const float StepX = SizeMeters.X / static_cast<float>(CountX);
	const float StepY = SizeMeters.Y / static_cast<float>(CountY);
	const FVector Scale(StepX, StepY, DSDress::TileThicknessMeters);

	for (int32 X = 0; X < CountX; ++X)
	{
		for (int32 Y = 0; Y < CountY; ++Y)
		{
			const FVector Offset(
				(static_cast<float>(X) + 0.5f) * StepX - SizeMeters.X * 0.5f,
				(static_cast<float>(Y) + 0.5f) * StepY - SizeMeters.Y * 0.5f,
				LiftMeters - DSDress::TileThicknessMeters * 0.5f);
			const FVector Center = (CenterMeters + Rotation.RotateVector(Offset)) * DSDress::Cm;
			AddInstance(Cube, Material, FTransform(Rotation, Center, Scale), false);
		}
	}
}

void UDSDistrictDresser::DressSurfaces(ADSGrayboxBuilder& Builder, const UDSDistrictDressing& Dressing)
{
	// The boxes stay visible under the tiles: their sides give raised roads and pads their thickness.
	if (UMaterialInterface* Road = MakeSurfaceMaterial(DSDress::LoadIfPresent(Dressing.RoadSurface), Dressing.RoadTiling, Dressing.WetMaxRoughness))
	{
		for (const FDSGrayboxRoad& Item : Builder.Roads)
		{
			const FVector Delta = Item.EndMeters - Item.StartMeters;
			const float Length = Delta.Size();
			if (Length > KINDA_SMALL_NUMBER)
			{
				TileSurface(Road, (Item.StartMeters + Item.EndMeters) * 0.5f, FVector2D(Length, Item.WidthMeters),
					Delta.Rotation(), Dressing.RoadTileMeters, DSDress::RoadLift);
			}
		}
	}

	if (UMaterialInterface* Pad = MakeSurfaceMaterial(DSDress::LoadIfPresent(Dressing.PadSurface), Dressing.PadTiling, Dressing.WetMaxRoughness))
	{
		for (const FDSGrayboxPad& Item : Builder.Pads)
		{
			TileSurface(Pad, Item.CenterMeters, Item.SizeMeters, FRotator::ZeroRotator, Dressing.PadTileMeters, DSDress::PadLift);
		}
	}

	if (UMaterialInterface* Ground = MakeSurfaceMaterial(DSDress::LoadIfPresent(Dressing.GroundSurface), Dressing.GroundTiling, 1.0f))
	{
		for (const FDSPartBox& Box : Builder.GetPartBoxes(EDSGrayboxPart::Ground))
		{
			const FVector Top = Box.CenterMeters + Box.Rotation.RotateVector(FVector(0.0f, 0.0f, Box.SizeMeters.Z * 0.5f));
			TileSurface(Ground, Top, FVector2D(Box.SizeMeters.X, Box.SizeMeters.Y), Box.Rotation, Dressing.GroundTileMeters, DSDress::GroundLift);
		}
	}
}

void UDSDistrictDresser::DressBuildings(ADSGrayboxBuilder& Builder, const UDSDistrictDressing& Dressing)
{
	UStaticMesh* Hall = DSDress::LoadIfPresent(Dressing.HallMesh);
	if (Hall == nullptr)
	{
		return;
	}

	const FVector HallMeters = Hall->GetBoundingBox().GetSize() / DSDress::Cm;
	const float HallLong = FMath::Max(static_cast<float>(FMath::Max(HallMeters.X, HallMeters.Y)), 1.0f);
	const float HallShort = FMath::Max(static_cast<float>(FMath::Min(HallMeters.X, HallMeters.Y)), 1.0f);

	for (const FDSPartBox& Box : Builder.GetPartBoxes(EDSGrayboxPart::Building))
	{
		// Split the warehouse into halls close to the mesh's own footprint, then stretch each to fit.
		const bool bLongX = Box.SizeMeters.X >= Box.SizeMeters.Y;
		const int32 CountX = FMath::Max(1, FMath::RoundToInt(Box.SizeMeters.X / (bLongX ? HallLong : HallShort)));
		const int32 CountY = FMath::Max(1, FMath::RoundToInt(Box.SizeMeters.Y / (bLongX ? HallShort : HallLong)));
		const float StepX = Box.SizeMeters.X / static_cast<float>(CountX);
		const float StepY = Box.SizeMeters.Y / static_cast<float>(CountY);

		for (int32 X = 0; X < CountX; ++X)
		{
			for (int32 Y = 0; Y < CountY; ++Y)
			{
				FDSPartBox Tile;
				Tile.Rotation = Box.Rotation;
				Tile.SizeMeters = FVector(StepX, StepY, Box.SizeMeters.Z);
				const FVector Offset(
					(static_cast<float>(X) + 0.5f) * StepX - Box.SizeMeters.X * 0.5f,
					(static_cast<float>(Y) + 0.5f) * StepY - Box.SizeMeters.Y * 0.5f,
					0.0f);
				Tile.CenterMeters = Box.CenterMeters + Box.Rotation.RotateVector(Offset);
				AddInstance(Hall, nullptr, FitToBox(*Hall, Tile, true), true);
			}
		}
	}
	DSDress::Hide(Builder, EDSGrayboxPart::Building);
}

void UDSDistrictDresser::DressContainers(ADSGrayboxBuilder& Builder, const UDSDistrictDressing& Dressing)
{
	const TArray<UStaticMesh*> Meshes = DSDress::LoadAll(Dressing.ContainerMeshes);
	if (Meshes.Num() == 0)
	{
		return;
	}

	const TArray<FDSPartBox>& Boxes = Builder.GetPartBoxes(EDSGrayboxPart::Container);
	for (int32 Index = 0; Index < Boxes.Num(); ++Index)
	{
		UStaticMesh* Mesh = Meshes[DSDress::Hash(Index, 17, 3) % static_cast<uint32>(Meshes.Num())];
		FDSPartBox Box = Boxes[Index];
		// Half the stacks face the other way, so doors are not all on one side.
		if (DSDress::Hash(Index, 5, 11) % 2u == 0u)
		{
			Box.Rotation.Yaw += 180.0f;
		}
		AddInstance(Mesh, nullptr, FitToBox(*Mesh, Box, true), true);
	}
	DSDress::Hide(Builder, EDSGrayboxPart::Container);
}

void UDSDistrictDresser::DressRails(ADSGrayboxBuilder& Builder, const UDSDistrictDressing& Dressing)
{
	UStaticMesh* Rail = DSDress::LoadIfPresent(Dressing.GuardrailMesh);
	if (Rail == nullptr)
	{
		return;
	}

	const FVector RailCm = Rail->GetBoundingBox().GetSize();
	const float PieceCm = FMath::Max(RailCm.X, RailCm.Y);
	const float CrossMeters = FMath::Min(RailCm.X, RailCm.Y) / DSDress::Cm;
	const float HeightMeters = RailCm.Z / DSDress::Cm;

	for (const FDSPartBox& Box : Builder.GetPartBoxes(EDSGrayboxPart::Rail))
	{
		// Turn the frame so local X runs along the rail, whichever box axis is longer.
		const bool bAlongX = Box.SizeMeters.X >= Box.SizeMeters.Y;
		const FQuat Frame = bAlongX ? FQuat(Box.Rotation) : FQuat(Box.Rotation) * FQuat(FRotator(0.0f, 90.0f, 0.0f));
		const float Length = bAlongX ? Box.SizeMeters.X : Box.SizeMeters.Y;
		const int32 Count = FMath::Max(1, FMath::RoundToInt(Length * DSDress::Cm / PieceCm));
		const float Step = Length / static_cast<float>(Count);
		const FVector Bottom = Box.CenterMeters - FQuat(Box.Rotation).RotateVector(FVector(0.0f, 0.0f, Box.SizeMeters.Z * 0.5f));

		for (int32 Index = 0; Index < Count; ++Index)
		{
			FDSPartBox Piece;
			Piece.Rotation = Frame.Rotator();
			Piece.SizeMeters = FVector(Step, CrossMeters, HeightMeters);
			const float Along = (static_cast<float>(Index) + 0.5f) * Step - Length * 0.5f;
			Piece.CenterMeters = Bottom + Frame.RotateVector(FVector(Along, 0.0f, HeightMeters * 0.5f));
			AddInstance(Rail, nullptr, FitToBox(*Rail, Piece, true), false);
		}
	}
	DSDress::Hide(Builder, EDSGrayboxPart::Rail);
}

void UDSDistrictDresser::DressPier(ADSGrayboxBuilder& Builder, const UDSDistrictDressing& Dressing)
{
	UStaticMesh* Barrier = DSDress::LoadIfPresent(Dressing.PierBarrierMesh);
	if (Barrier == nullptr)
	{
		return;
	}
	const TArray<UStaticMesh*> Bollards = DSDress::LoadAll(Dressing.BollardMeshes);

	const FVector BarrierCm = Barrier->GetBoundingBox().GetSize();
	const float PieceCm = FMath::Max(BarrierCm.X, BarrierCm.Y);
	const float CrossMeters = FMath::Min(BarrierCm.X, BarrierCm.Y) / DSDress::Cm;
	const float HeightMeters = BarrierCm.Z / DSDress::Cm;
	const int32 Every = FMath::Max(2, Dressing.BollardEvery);

	for (const FDSPartBox& Box : Builder.GetPartBoxes(EDSGrayboxPart::Barrier))
	{
		const bool bAlongX = Box.SizeMeters.X >= Box.SizeMeters.Y;
		const FQuat Frame = bAlongX ? FQuat(Box.Rotation) : FQuat(Box.Rotation) * FQuat(FRotator(0.0f, 90.0f, 0.0f));
		const float Length = bAlongX ? Box.SizeMeters.X : Box.SizeMeters.Y;
		const int32 Count = FMath::Max(1, FMath::RoundToInt(Length * DSDress::Cm / PieceCm));
		const float Step = Length / static_cast<float>(Count);
		const FVector Bottom = Box.CenterMeters - FQuat(Box.Rotation).RotateVector(FVector(0.0f, 0.0f, Box.SizeMeters.Z * 0.5f));

		for (int32 Index = 0; Index < Count; ++Index)
		{
			const float Along = (static_cast<float>(Index) + 0.5f) * Step - Length * 0.5f;
			const FVector SlotBottom = Bottom + Frame.RotateVector(FVector(Along, 0.0f, 0.0f));

			if (Bollards.Num() > 0 && Index % Every == Every / 2)
			{
				// A bollard at its own size, standing on the pier where this barrier piece would be.
				UStaticMesh* Bollard = Bollards[(Index / Every) % Bollards.Num()];
				const FBox MeshBounds = Bollard->GetBoundingBox();
				const FVector Pivot(MeshBounds.GetCenter().X, MeshBounds.GetCenter().Y, MeshBounds.Min.Z);
				const FTransform Placed(Frame, SlotBottom * DSDress::Cm - Frame.RotateVector(Pivot), FVector::OneVector);
				AddInstance(Bollard, nullptr, Placed, true);
				AddCollisionBox(Bollard, Placed);
				continue;
			}

			FDSPartBox Piece;
			Piece.Rotation = Frame.Rotator();
			Piece.SizeMeters = FVector(Step, CrossMeters, HeightMeters);
			Piece.CenterMeters = SlotBottom + Frame.RotateVector(FVector(0.0f, 0.0f, HeightMeters * 0.5f));
			AddInstance(Barrier, nullptr, FitToBox(*Barrier, Piece, true), true);
		}
	}
	DSDress::Hide(Builder, EDSGrayboxPart::Barrier);
}

void UDSDistrictDresser::DressPillars(ADSGrayboxBuilder& Builder, const UDSDistrictDressing& Dressing)
{
	UMaterialInterface* Rock = MakeSurfaceMaterial(DSDress::LoadIfPresent(Dressing.PillarSurface), Dressing.PillarTiling, 1.0f);
	UInstancedStaticMeshComponent* Pillars = Builder.GetPartMesh(EDSGrayboxPart::Pillar);
	if (Rock != nullptr && Pillars != nullptr)
	{
		// The builder sets its own material back on every rebuild.
		Pillars->SetMaterial(0, Rock);
	}
}

void UDSDistrictDresser::DressStreetLights(ADSGrayboxBuilder& Builder, const UDSDistrictDressing& Dressing)
{
	UStaticMesh* Light = DSDress::LoadIfPresent(Dressing.StreetLightMesh);
	if (Light == nullptr)
	{
		return;
	}

	const FBox MeshBounds = Light->GetBoundingBox();
	const float Scale = Builder.LampHeightMeters * DSDress::Cm / FMath::Max(MeshBounds.GetSize().Z, 1.0f);

	TArray<FDSLampPlacement> Lamps;
	Builder.GetLampPlacements(Lamps);
	for (const FDSLampPlacement& Lamp : Lamps)
	{
		FVector Toward = Lamp.HeadMeters - Lamp.BaseMeters;
		Toward.Z = 0.0f;
		if (!Toward.Normalize())
		{
			Toward = FVector::ForwardVector;
		}
		// Turn the mesh's +Y toward the road. The pivot is taken as the foot of the pole.
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Toward.Y, Toward.X)) - 90.0f + Dressing.StreetLightYawOffset;
		const FQuat Rotation(FRotator(0.0f, Yaw, 0.0f));
		const FVector Foot = Lamp.BaseMeters * DSDress::Cm - Rotation.RotateVector(FVector(0.0f, 0.0f, MeshBounds.Min.Z * Scale));
		AddInstance(Light, nullptr, FTransform(Rotation, Foot, FVector(Scale)), false);
	}
	DSDress::Hide(Builder, EDSGrayboxPart::LampPole);
	DSDress::Hide(Builder, EDSGrayboxPart::LampHead);
}

void UDSDistrictDresser::DressPads(ADSGrayboxBuilder& Builder, const UDSDistrictDressing& Dressing)
{
	const TArray<UStaticMesh*> Barrels = DSDress::LoadAll(Dressing.BarrelMeshes);
	UStaticMesh* Pallet = DSDress::LoadIfPresent(Dressing.PalletMesh);
	const TArray<UMaterialInterface*> Puddles = DSDress::LoadAll(Dressing.PuddleDecals);

	auto InsideRing = [&Builder](const FVector2D& Point, float Margin)
	{
		for (const FDSGrayboxSignal& Spot : Builder.Signals)
		{
			if (FVector2D::Distance(Point, FVector2D(Spot.LocationMeters.X, Spot.LocationMeters.Y)) < Spot.RadiusMeters + Margin)
			{
				return true;
			}
		}
		return false;
	};
	auto NearRingCenter = [&Builder](const FVector2D& Point)
	{
		for (const FDSGrayboxSignal& Spot : Builder.Signals)
		{
			if (FVector2D::Distance(Point, FVector2D(Spot.LocationMeters.X, Spot.LocationMeters.Y)) < Spot.RadiusMeters * 0.5f)
			{
				return true;
			}
		}
		return false;
	};
	auto OnRoad = [&Builder](const FVector2D& Point, float SurfaceZ)
	{
		for (const FDSGrayboxRoad& Road : Builder.Roads)
		{
			const FVector2D Start(Road.StartMeters.X, Road.StartMeters.Y);
			const FVector2D Span = FVector2D(Road.EndMeters.X, Road.EndMeters.Y) - Start;
			const float Length = Span.Size();
			if (Length < KINDA_SMALL_NUMBER || FMath::Abs(Road.StartMeters.Z - SurfaceZ) > 3.0f)
			{
				continue;
			}
			const FVector2D Dir = Span / Length;
			const FVector2D Offset = Point - Start;
			const float Along = FVector2D::DotProduct(Offset, Dir);
			const float Across = FMath::Abs(Offset.X * Dir.Y - Offset.Y * Dir.X);
			if (Along > -1.0f && Along < Length + 1.0f && Across < Road.WidthMeters * 0.5f + 1.0f)
			{
				return true;
			}
		}
		return false;
	};
	auto PlaceOnFloor = [this](UStaticMesh* Mesh, const FVector& FloorMeters, float Yaw)
	{
		const FBox MeshBounds = Mesh->GetBoundingBox();
		const FQuat Rotation(FRotator(0.0f, Yaw, 0.0f));
		const FVector Pivot(MeshBounds.GetCenter().X, MeshBounds.GetCenter().Y, MeshBounds.Min.Z);
		const FTransform Placed(Rotation, FloorMeters * DSDress::Cm - Rotation.RotateVector(Pivot), FVector::OneVector);
		AddInstance(Mesh, nullptr, Placed, true);
		AddCollisionBox(Mesh, Placed);
	};

	for (int32 PadIndex = 0; PadIndex < Builder.Pads.Num(); ++PadIndex)
	{
		const FDSGrayboxPad& Pad = Builder.Pads[PadIndex];
		const bool bGround = Pad.CenterMeters.Z < 1.0f;
		const float HalfX = Pad.SizeMeters.X * 0.5f;
		const float HalfY = Pad.SizeMeters.Y * 0.5f;
		if (!bGround || FMath::Min(Pad.SizeMeters.X, Pad.SizeMeters.Y) < Dressing.PropPadMinMeters)
		{
			continue;
		}
		const float Floor = Pad.CenterMeters.Z + DSDress::PadLift;

		// Barrel and pallet clusters in a few corners.
		const FVector2D Corners[4] = { FVector2D(1, 1), FVector2D(-1, 1), FVector2D(1, -1), FVector2D(-1, -1) };
		const int32 FirstCorner = static_cast<int32>(DSDress::Hash(PadIndex, 31, 7) % 4u);
		for (int32 Pick = 0; Pick < FMath::Min(Dressing.PropCornersPerPad, 4); ++Pick)
		{
			const FVector2D Sign = Corners[(FirstCorner + Pick) % 4];
			const FVector2D Anchor(
				Pad.CenterMeters.X + Sign.X * (HalfX - DSDress::PropCornerInsetMeters),
				Pad.CenterMeters.Y + Sign.Y * (HalfY - DSDress::PropCornerInsetMeters));
			// Offsets point back into the pad from the corner.
			const FVector2D Items[5] = { FVector2D(0, 0), FVector2D(0.9f, 0.3f), FVector2D(0.3f, 1.0f), FVector2D(2.6f, 0.4f), FVector2D(0.6f, 2.8f) };
			for (int32 Item = 0; Item < 5; ++Item)
			{
				const FVector2D Point = Anchor - Sign * Items[Item];
				if (InsideRing(Point, DSDress::PropRingMarginMeters) || OnRoad(Point, Pad.CenterMeters.Z))
				{
					continue;
				}
				const uint32 Seed = DSDress::Hash(PadIndex, Pick, Item);
				const float Yaw = DSDress::Unit(Seed) * 360.0f;
				if (Item < 3 && Barrels.Num() > 0)
				{
					PlaceOnFloor(Barrels[Seed % static_cast<uint32>(Barrels.Num())], FVector(Point, Floor), Yaw);
				}
				else if (Item >= 3 && Pallet != nullptr)
				{
					const int32 Stack = 1 + static_cast<int32>(Seed % 3u);
					const float LayerCm = Pallet->GetBoundingBox().GetSize().Z;
					for (int32 Layer = 0; Layer < Stack; ++Layer)
					{
						const float LayerYaw = Yaw + (DSDress::Unit(Seed + static_cast<uint32>(Layer)) - 0.5f) * 12.0f;
						PlaceOnFloor(Pallet, FVector(Point, Floor + LayerCm * Layer / DSDress::Cm), LayerYaw);
					}
				}
			}
		}

		// Puddles in the outer part of the pad, away from the middle of every ring.
		if (Puddles.Num() == 0)
		{
			continue;
		}
		int32 Placed = 0;
		for (int32 Try = 0; Try < Dressing.PuddlesPerPad * 6 && Placed < Dressing.PuddlesPerPad; ++Try)
		{
			const uint32 Seed = DSDress::Hash(PadIndex, Try, 97);
			const float Angle = DSDress::Unit(Seed) * 2.0f * UE_PI;
			const float Reach = FMath::Lerp(0.5f, 0.9f, DSDress::Unit(Seed / 7u));
			const FVector2D Point(
				Pad.CenterMeters.X + FMath::Cos(Angle) * (HalfX - 3.0f) * Reach,
				Pad.CenterMeters.Y + FMath::Sin(Angle) * (HalfY - 3.0f) * Reach);
			if (NearRingCenter(Point) || OnRoad(Point, Pad.CenterMeters.Z))
			{
				continue;
			}

			const float Size = FMath::Lerp(Dressing.PuddleMinMeters, Dressing.PuddleMaxMeters, DSDress::Unit(Seed / 13u));
			UDecalComponent* Decal = NewObject<UDecalComponent>(GetOwner(), NAME_None, RF_Transient);
			Decal->SetupAttachment(this);
			Decal->SetDecalMaterial(Puddles[Seed % static_cast<uint32>(Puddles.Num())]);
			// Half extents: depth along X, then the footprint.
			Decal->DecalSize = FVector(DSDress::PuddleDepthCm, Size * 50.0f, Size * 50.0f);
			Decal->SetRelativeLocation(FVector(Point, Floor) * DSDress::Cm);
			// Decals project along their X axis, so pitch it straight down.
			Decal->SetRelativeRotation(FRotator(-90.0f, DSDress::Unit(Seed / 17u) * 360.0f, 0.0f));
			Decal->SetFadeScreenSize(0.001f);
			Decal->RegisterComponent();
			Decals.Add(Decal);
			++Placed;
		}
	}
}
