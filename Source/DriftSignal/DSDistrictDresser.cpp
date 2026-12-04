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
		// In the editor a missing pack is normal (packs are git-ignored) and is skipped quietly. A cooked game always tries
		// the load and logs a miss, so a pack left out of the cook shows up in the log instead of as plain boxes.
		const FSoftObjectPath& Path = Ptr.ToSoftObjectPath();
		if (!FPlatformProperties::RequiresCookedData() && !FPackageName::DoesPackageExist(Path.GetLongPackageName()))
		{
			return nullptr;
		}
		T* Loaded = Ptr.LoadSynchronous();
		if (Loaded == nullptr && FPlatformProperties::RequiresCookedData())
		{
			UE_LOG(LogDriftSignal, Warning, TEXT("Dressing asset %s did not load in the cooked game."), *Path.ToString());
		}
		return Loaded;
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
	return DSDress::LoadIfPresent(Dressing.HallWallMesh) != nullptr || DSDress::LoadIfPresent(Dressing.HallMesh) != nullptr;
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
	DressPlacedProps(Dressing);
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

	if (UMaterialInterface* Ground = MakeSurfaceMaterial(DSDress::LoadIfPresent(Dressing.GroundSurface), Dressing.GroundTiling, Dressing.GroundMaxRoughness))
	{
		for (const FDSPartBox& Box : Builder.GetPartBoxes(EDSGrayboxPart::Ground))
		{
			const FVector Top = Box.CenterMeters + Box.Rotation.RotateVector(FVector(0.0f, 0.0f, Box.SizeMeters.Z * 0.5f));
			TileSurface(Ground, Top, FVector2D(Box.SizeMeters.X, Box.SizeMeters.Y), Box.Rotation, Dressing.GroundTileMeters, DSDress::GroundLift);
		}
	}
}

bool UDSDistrictDresser::DressHallShell(ADSGrayboxBuilder& Builder, const UDSDistrictDressing& Dressing)
{
	UStaticMesh* Wall = DSDress::LoadIfPresent(Dressing.HallWallMesh);
	if (Wall == nullptr)
	{
		return false;
	}
	UStaticMesh* Plinth = DSDress::LoadIfPresent(Dressing.HallPlinthMesh);
	UStaticMesh* Corner = DSDress::LoadIfPresent(Dressing.HallCornerMesh);
	UStaticMesh* Eaves = DSDress::LoadIfPresent(Dressing.HallEavesMesh);
	UStaticMesh* Door = DSDress::LoadIfPresent(Dressing.HallDoorMesh);
	UStaticMesh* Roof = DSDress::LoadIfPresent(Dressing.HallRoofMesh);
	UStaticMesh* LampCube = LoadObject<UStaticMesh>(nullptr, DSDress::CubePath);
	UMaterialInterface* DoorLamp = DSDress::LoadIfPresent(Dressing.DoorLampMaterial);
	const TArray<UStaticMesh*> Barrels = DSDress::LoadAll(Dressing.BarrelMeshes);
	UStaticMesh* Pallet = DSDress::LoadIfPresent(Dressing.PalletMesh);
	int32 DoorCount = 0;

	auto SizeOf = [](const UStaticMesh* Mesh) { return Mesh->GetBoundingBox().GetSize() / DSDress::Cm; };
	const FVector WallSize = SizeOf(Wall);
	const float WallThick = FMath::Max(static_cast<float>(FMath::Min(WallSize.X, WallSize.Y)), 0.05f);
	const float Panel = FMath::Max(Dressing.HallPanelMeters, 1.0f);

	for (const FDSPartBox& Box : Builder.GetPartBoxes(EDSGrayboxPart::Building))
	{
		const FVector Half = Box.SizeMeters * 0.5f;
		const float Height = Box.SizeMeters.Z;
		const float PlinthHeight = Plinth != nullptr ? FMath::Min(Dressing.HallPlinthMeters, Height * 0.5f) : 0.0f;
		const FQuat BoxFrame(Box.Rotation);
		const FVector Bottom = Box.CenterMeters - BoxFrame.RotateVector(FVector(0.0f, 0.0f, Half.Z));

		// Places a piece in the box frame. LocalCenter is from the middle of the box floor, Size is in the piece's own frame.
		auto PutWith = [&](UStaticMesh* Mesh, UMaterialInterface* Material, const FVector& LocalCenter, const FVector& Size, float Yaw, bool bShadow)
		{
			FDSPartBox Piece;
			Piece.Rotation = (BoxFrame * FQuat(FRotator(0.0f, Yaw, 0.0f))).Rotator();
			Piece.SizeMeters = Size;
			Piece.CenterMeters = Bottom + BoxFrame.RotateVector(LocalCenter);
			AddInstance(Mesh, Material, FitToBox(*Mesh, Piece, false), bShadow);
		};
		auto Put = [&](UStaticMesh* Mesh, const FVector& LocalCenter, const FVector& Size, float Yaw)
		{
			PutWith(Mesh, nullptr, LocalCenter, Size, Yaw, true);
		};
		// A prop standing on the ground in the box frame, keeping its own size; it also gets a hidden collision box.
		auto PutProp = [&](UStaticMesh* Mesh, const FVector& LocalFloor, float Yaw)
		{
			const FBox MeshBounds = Mesh->GetBoundingBox();
			const FQuat Rotation = BoxFrame * FQuat(FRotator(0.0f, Yaw, 0.0f));
			const FVector Pivot(MeshBounds.GetCenter().X, MeshBounds.GetCenter().Y, MeshBounds.Min.Z);
			const FVector Floor = (Bottom + BoxFrame.RotateVector(LocalFloor)) * DSDress::Cm;
			const FTransform Placed(Rotation, Floor - Rotation.RotateVector(Pivot), FVector::OneVector);
			AddInstance(Mesh, nullptr, Placed, true);
			AddCollisionBox(Mesh, Placed);
		};

		// Faces in the box frame: 0 +Y and 1 -Y run along X; 2 +X and 3 -X run along Y.
		for (int32 Face = 0; Face < 4; ++Face)
		{
			const bool bAlongX = Face < 2;
			const float Sign = (Face % 2 == 0) ? 1.0f : -1.0f;
			const float Length = bAlongX ? Box.SizeMeters.X : Box.SizeMeters.Y;
			const float HalfDepth = bAlongX ? Half.Y : Half.X;
			// Turns a piece's +Y to face out of the building.
			float Yaw = bAlongX ? (Sign > 0.0f ? 0.0f : 180.0f) : (Sign > 0.0f ? -90.0f : 90.0f);
			if (Dressing.bFlipHallWalls)
			{
				Yaw += 180.0f;
			}
			auto At = [bAlongX, Sign](float Along, float Out, float Up)
			{
				return bAlongX ? FVector(Along, Sign * Out, Up) : FVector(Sign * Out, Along, Up);
			};

			const int32 Panels = FMath::Max(1, FMath::RoundToInt(Length / Panel));
			const float Width = Length / static_cast<float>(Panels);
			const float Inset = HalfDepth - WallThick * 0.5f;
			for (int32 Index = 0; Index < Panels; ++Index)
			{
				const float Along = -Length * 0.5f + (static_cast<float>(Index) + 0.5f) * Width;
				if (Plinth != nullptr)
				{
					Put(Plinth, At(Along, Inset, PlinthHeight * 0.5f), FVector(Width, WallThick, PlinthHeight), Yaw);
				}
				const float WallHeight = Height - PlinthHeight;
				Put(Wall, At(Along, Inset, PlinthHeight + WallHeight * 0.5f), FVector(Width, WallThick, WallHeight), Yaw);
			}

			if (Door != nullptr && Length >= Dressing.HallDoorSpacingMeters)
			{
				const FVector DoorSize = SizeOf(Door);
				const float DoorWidth = static_cast<float>(FMath::Max(DoorSize.X, DoorSize.Y));
				const float DoorDepth = static_cast<float>(FMath::Min(DoorSize.X, DoorSize.Y));
				const float DoorHeight = FMath::Min(static_cast<float>(DoorSize.Z), Height - 1.0f);
				const int32 Doors = FMath::Max(1, FMath::FloorToInt(Length / Dressing.HallDoorSpacingMeters));
				for (int32 Index = 0; Index < Doors; ++Index)
				{
					const float Along = -Length * 0.5f + (static_cast<float>(Index) + 0.5f) * Length / static_cast<float>(Doors);
					Put(Door, At(Along, HalfDepth + DoorDepth * 0.5f - 0.05f, DoorHeight * 0.5f), FVector(DoorWidth, DoorDepth, DoorHeight), Yaw);

					// A small always-on lamp over the door.
					if (LampCube != nullptr && DoorLamp != nullptr)
					{
						const FVector LampSize = Dressing.DoorLampSizeMeters;
						PutWith(LampCube, DoorLamp, At(Along, HalfDepth + DoorDepth + LampSize.Y * 0.5f, DoorHeight + 0.5f + LampSize.Z * 0.5f), LampSize, Yaw, false);
					}

					// Every few doors: two barrels and a pallet against the wall beside the door.
					++DoorCount;
					if (Dressing.DoorPropsEvery > 0 && DoorCount % Dressing.DoorPropsEvery == 0)
					{
						const float Beside = DoorWidth * 0.5f + 1.4f;
						const float Off = HalfDepth + 0.7f;
						const uint32 Seed = DSDress::Hash(DoorCount, Face, 41);
						const float Dir = (Seed % 2u == 0u) ? 1.0f : -1.0f;
						if (Barrels.Num() > 0)
						{
							PutProp(Barrels[Seed % static_cast<uint32>(Barrels.Num())], At(Along + Dir * Beside, Off, 0.0f), DSDress::Unit(Seed) * 360.0f);
							PutProp(Barrels[(Seed / 3u) % static_cast<uint32>(Barrels.Num())], At(Along + Dir * (Beside + 0.9f), Off + 0.2f, 0.0f), DSDress::Unit(Seed / 5u) * 360.0f);
						}
						if (Pallet != nullptr)
						{
							PutProp(Pallet, At(Along + Dir * (Beside + 2.6f), Off + 0.3f, 0.0f), Yaw);
						}
					}
				}
			}

			if (Eaves != nullptr)
			{
				const FVector EavesSize = SizeOf(Eaves);
				const float PieceLength = FMath::Max(static_cast<float>(FMath::Max(EavesSize.X, EavesSize.Y)), 0.5f);
				const float EavesDepth = static_cast<float>(FMath::Min(EavesSize.X, EavesSize.Y));
				const int32 Pieces = FMath::Max(1, FMath::RoundToInt(Length / PieceLength));
				const float Step = Length / static_cast<float>(Pieces);
				for (int32 Index = 0; Index < Pieces; ++Index)
				{
					const float Along = -Length * 0.5f + (static_cast<float>(Index) + 0.5f) * Step;
					Put(Eaves, At(Along, HalfDepth + EavesDepth * 0.5f, Height - EavesSize.Z * 0.5f), FVector(Step, EavesDepth, EavesSize.Z), Yaw);
				}
			}
		}

		if (Corner != nullptr)
		{
			const FVector CornerSize = SizeOf(Corner);
			const float Side = static_cast<float>(FMath::Max(CornerSize.X, CornerSize.Y));
			for (int32 Index = 0; Index < 4; ++Index)
			{
				const float SignX = (Index & 1) ? 1.0f : -1.0f;
				const float SignY = (Index & 2) ? 1.0f : -1.0f;
				Put(Corner, FVector(SignX * Half.X, SignY * Half.Y, Half.Z), FVector(Side, Side, Height), 0.0f);
			}
		}

		if (Roof != nullptr)
		{
			const float Plate = FMath::Max(Dressing.HallRoofTileMeters, 1.0f);
			const float Thick = FMath::Max(static_cast<float>(SizeOf(Roof).Z), 0.02f);
			const int32 CountX = FMath::Max(1, FMath::RoundToInt(Box.SizeMeters.X / Plate));
			const int32 CountY = FMath::Max(1, FMath::RoundToInt(Box.SizeMeters.Y / Plate));
			const float StepX = Box.SizeMeters.X / static_cast<float>(CountX);
			const float StepY = Box.SizeMeters.Y / static_cast<float>(CountY);
			for (int32 X = 0; X < CountX; ++X)
			{
				for (int32 Y = 0; Y < CountY; ++Y)
				{
					const FVector Local(
						-Half.X + (static_cast<float>(X) + 0.5f) * StepX,
						-Half.Y + (static_cast<float>(Y) + 0.5f) * StepY,
						Height - Thick * 0.5f + 0.02f);
					Put(Roof, Local, FVector(StepX, StepY, Thick), 0.0f);
				}
			}
		}
	}

	DSDress::Hide(Builder, EDSGrayboxPart::Building);
	return true;
}

void UDSDistrictDresser::DressPlacedProps(const UDSDistrictDressing& Dressing)
{
	for (const FDSDressingProp& Prop : Dressing.PlacedProps)
	{
		UStaticMesh* Mesh = DSDress::LoadIfPresent(Prop.Mesh);
		if (Mesh == nullptr)
		{
			continue;
		}
		const FBox MeshBounds = Mesh->GetBoundingBox();
		const FQuat Rotation(FRotator(0.0f, Prop.Yaw, 0.0f));
		const FVector Pivot(MeshBounds.GetCenter().X, MeshBounds.GetCenter().Y, MeshBounds.Min.Z);
		const FVector Floor = (Prop.LocationMeters + FVector(0.0f, 0.0f, DSDress::GroundLift)) * DSDress::Cm;
		const FTransform Placed(Rotation, Floor - Rotation.RotateVector(Pivot), FVector::OneVector);
		AddInstance(Mesh, nullptr, Placed, true);
		AddCollisionBox(Mesh, Placed);
	}
}

void UDSDistrictDresser::DressBuildings(ADSGrayboxBuilder& Builder, const UDSDistrictDressing& Dressing)
{
	if (DressHallShell(Builder, Dressing))
	{
		return;
	}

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
	const TArray<UStaticMesh*> Full = DSDress::LoadAll(Dressing.ContainerMeshes);
	UStaticMesh* HalfMesh = DSDress::LoadIfPresent(Dressing.HalfContainerMesh);
	const TArray<UMaterialInterface*> Paints = DSDress::LoadAll(Dressing.ContainerMaterials);
	if (Full.Num() == 0 && HalfMesh == nullptr)
	{
		return;
	}

	const TArray<FDSPartBox>& Boxes = Builder.GetPartBoxes(EDSGrayboxPart::Container);
	for (int32 Index = 0; Index < Boxes.Num(); ++Index)
	{
		const uint32 Seed = DSDress::Hash(Index, 17, 3);
		FDSPartBox Box = Boxes[Index];
		// Half the stacks face the other way, so doors are not all on one side.
		if (DSDress::Hash(Index, 5, 11) % 2u == 0u)
		{
			Box.Rotation.Yaw += 180.0f;
		}
		auto PaintFor = [&Paints](uint32 Pick) { return Paints.Num() > 0 ? Paints[Pick % static_cast<uint32>(Paints.Num())] : nullptr; };

		const bool bPair = HalfMesh != nullptr && (Full.Num() == 0 || DSDress::Unit(Seed) < Dressing.HalfContainerShare);
		if (!bPair)
		{
			UStaticMesh* Mesh = Full[Seed % static_cast<uint32>(Full.Num())];
			AddInstance(Mesh, PaintFor(Seed / 3u), FitToBox(*Mesh, Box, true), true);
			continue;
		}

		// Two short containers end to end in one slot, each painted on its own.
		const bool bLongX = Box.SizeMeters.X >= Box.SizeMeters.Y;
		const float Length = bLongX ? Box.SizeMeters.X : Box.SizeMeters.Y;
		constexpr float GapMeters = 0.15f;
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const float Offset = (Side == 0 ? -0.25f : 0.25f) * Length;
			FDSPartBox Piece = Box;
			Piece.CenterMeters = Box.CenterMeters + FQuat(Box.Rotation).RotateVector(bLongX ? FVector(Offset, 0.0f, 0.0f) : FVector(0.0f, Offset, 0.0f));
			if (bLongX)
			{
				Piece.SizeMeters.X = Length * 0.5f - GapMeters;
			}
			else
			{
				Piece.SizeMeters.Y = Length * 0.5f - GapMeters;
			}
			AddInstance(HalfMesh, PaintFor(Seed / 7u + static_cast<uint32>(Side)), FitToBox(*HalfMesh, Piece, true), true);
		}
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
		// Turn the mesh's +Y toward the road, plus the yaw offset. The pole foot (StreetLightPoleOffsetCm) lands on the lamp base,
		// so the spot lights under the builder's lamp heads stay under the mesh's head.
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Toward.Y, Toward.X)) - 90.0f + Dressing.StreetLightYawOffset;
		const FQuat Rotation(FRotator(0.0f, Yaw, 0.0f));
		const FVector PoleLocal(Dressing.StreetLightPoleOffsetCm.X, Dressing.StreetLightPoleOffsetCm.Y, MeshBounds.Min.Z);
		const FVector Foot = Lamp.BaseMeters * DSDress::Cm - Rotation.RotateVector(PoleLocal * Scale);
		AddInstance(Light, nullptr, FTransform(Rotation, Foot, FVector(Scale)), false);
	}
	if (UMaterialInterface* Bulb = DSDress::LoadIfPresent(Dressing.StreetLightBulbMaterial))
	{
		if (UInstancedStaticMeshComponent* Lights = GetComponent(Light, nullptr, false))
		{
			Lights->SetMaterialByName(Dressing.StreetLightBulbSlot, Bulb);
		}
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
			const float Reach = FMath::Lerp(Dressing.PuddleEdgeBand.X, Dressing.PuddleEdgeBand.Y, DSDress::Unit(Seed / 7u));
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
