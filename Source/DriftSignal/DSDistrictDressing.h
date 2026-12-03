// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DSDistrictDressing.generated.h"

class UMaterialInterface;
class UStaticMesh;

/** A model placed at its own size somewhere in the district, builder-local meters. */
USTRUCT(BlueprintType)
struct FDSDressingProp
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Prop")
	TSoftObjectPtr<UStaticMesh> Mesh;

	/** Ground point under the middle of the mesh. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Prop")
	FVector LocationMeters = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Prop")
	float Yaw = 0.0f;
};

/**
 * Which imported models and surfaces replace the graybox boxes. Every slot is optional: an empty slot,
 * or a path whose asset is not in the project, keeps the gray box for that job. Paths are soft, so a
 * clean clone without the third-party packs still loads and builds.
 * Sizes are meters. ADSGrayboxBuilder uses this asset if one is assigned, otherwise these class defaults.
 */
UCLASS(BlueprintType)
class UDSDistrictDressing : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:

	UDSDistrictDressing();

	// Surfaces. Each is drawn as flat tiles about TileMeters wide so the texture repeats at a fixed size.
	// The original boxes stay, hidden, and keep their collision.

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Surfaces")
	TSoftObjectPtr<UMaterialInterface> RoadSurface;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Surfaces")
	TSoftObjectPtr<UMaterialInterface> PadSurface;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Surfaces")
	TSoftObjectPtr<UMaterialInterface> GroundSurface;

	/** Put on the concrete pillars under the hill road. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Surfaces")
	TSoftObjectPtr<UMaterialInterface> PillarSurface;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Surfaces", meta=(ClampMin="1.0"))
	float RoadTileMeters = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Surfaces", meta=(ClampMin="1.0"))
	float PadTileMeters = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Surfaces", meta=(ClampMin="1.0"))
	float GroundTileMeters = 25.0f;

	/** "Tiling" scalar on the Fab surface material, per tile. Higher repeats the texture more. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Surfaces", meta=(ClampMin="0.01"))
	float RoadTiling = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Surfaces", meta=(ClampMin="0.01"))
	float PadTiling = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Surfaces", meta=(ClampMin="0.01"))
	float GroundTiling = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Surfaces", meta=(ClampMin="0.01"))
	float PillarTiling = 1.5f;

	/** "Max Roughness" on road and pad tiles. Lower reads wetter. 1 leaves the texture as scanned. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Surfaces", meta=(ClampMin="0.0", ClampMax="1.0"))
	float WetMaxRoughness = 0.4f;

	/** "Max Roughness" on the ground tiles. Keep it near WetMaxRoughness so the whole district reads equally damp. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Surfaces", meta=(ClampMin="0.0", ClampMax="1.0"))
	float GroundMaxRoughness = 1.0f;

	// Models

	// Warehouses. When the Hall Shell wall piece loads, every warehouse box is clad from these pieces.
	// Otherwise HallMesh is stretched over it in tiles. Window bands, pilasters, and doors are skipped either way.

	/** Ribbed wall panel, stretched up from the plinth to the roof. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Warehouses")
	TSoftObjectPtr<UStaticMesh> HallWallMesh;

	/** Concrete plinth panel along the bottom of every wall. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Warehouses")
	TSoftObjectPtr<UStaticMesh> HallPlinthMesh;

	/** Corner trim, stretched to the wall height. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Warehouses")
	TSoftObjectPtr<UStaticMesh> HallCornerMesh;

	/** Eaves trim along the top of every wall. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Warehouses")
	TSoftObjectPtr<UStaticMesh> HallEavesMesh;

	/** Roller door set on long walls. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Warehouses")
	TSoftObjectPtr<UStaticMesh> HallDoorMesh;

	/** Flat plates tiled over the roof. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Warehouses")
	TSoftObjectPtr<UStaticMesh> HallRoofMesh;

	/** Turn every wall piece around if the ribbed face points into the building. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Warehouses")
	bool bFlipHallWalls = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Warehouses", meta=(ClampMin="1.0"))
	float HallPanelMeters = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Warehouses", meta=(ClampMin="0.0"))
	float HallPlinthMeters = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Warehouses", meta=(ClampMin="1.0"))
	float HallRoofTileMeters = 4.0f;

	/** Walls at least this long get a roller door about every this many meters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Warehouses", meta=(ClampMin="8.0"))
	float HallDoorSpacingMeters = 24.0f;

	/** Fallback when the Hall Shell pieces are missing: one hall mesh stretched over each tile. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Warehouses")
	TSoftObjectPtr<UStaticMesh> HallMesh;

	// Containers

	/** Full-length containers, fitted to each yard slot. One is picked per slot with a fixed pattern. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Models")
	TArray<TSoftObjectPtr<UStaticMesh>> ContainerMeshes;

	/** Paint variants put on ContainerMeshes. Empty keeps each mesh's own material. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Models")
	TArray<TSoftObjectPtr<UMaterialInterface>> ContainerMaterials;

	/** Half-length container; a slot can hold two of these instead of one long one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Models")
	TSoftObjectPtr<UStaticMesh> HalfContainerMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Models", meta=(ClampMin="0.0", ClampMax="1.0"))
	float HalfContainerShare = 0.3f;

	/** Models at their own size and place, such as container groups that do not fit a yard slot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Models")
	TArray<FDSDressingProp> PlacedProps;

	/** Tiled along every rail: hill road edges and raised pad edges. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Models")
	TSoftObjectPtr<UStaticMesh> GuardrailMesh;

	/** Tiled along the pier's water side. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Models")
	TSoftObjectPtr<UStaticMesh> PierBarrierMesh;

	/** Every BollardEvery-th pier barrier slot holds a bollard instead. Alternates through this list. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Models")
	TArray<TSoftObjectPtr<UStaticMesh>> BollardMeshes;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Models", meta=(ClampMin="2"))
	int32 BollardEvery = 6;

	/** Replaces the box lamp pole and head. The night look's spot lights stay where they are. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Models")
	TSoftObjectPtr<UStaticMesh> StreetLightMesh;

	/** Added to the yaw that turns the mesh's +Y toward the road. Use 180 if the arm faces away. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Models")
	float StreetLightYawOffset = 0.0f;

	/**
	 * Where the foot of the pole sits in the mesh's own space, in unscaled cm (Z is ignored; the bounds bottom is used).
	 * The mesh is placed so this point lands on the builder's lamp base. The default matches
	 * Street_Light_A_05, whose pivot is about 3.66 m off the pole (about 9 m once scaled to the lamp height).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Models")
	FVector StreetLightPoleOffsetCm = FVector(0.0f, 365.8f, 0.0f);

	/** Emissive material put on the street light's bulb slot, so every lamp head glows whether or not a spot light is near. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Models")
	TSoftObjectPtr<UMaterialInterface> StreetLightBulbMaterial;

	/** Material slot name of the bulb on StreetLightMesh. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Models")
	FName StreetLightBulbSlot = TEXT("Light");

	// Props on the drift pads, kept to the corners and out of every signal ring.

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Props")
	TArray<TSoftObjectPtr<UStaticMesh>> BarrelMeshes;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Props")
	TSoftObjectPtr<UStaticMesh> PalletMesh;

	/** Corners per pad that get a barrel and pallet cluster. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Props", meta=(ClampMin="0", ClampMax="4"))
	int32 PropCornersPerPad = 2;

	/** Deferred decal materials. One is picked per puddle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Props")
	TArray<TSoftObjectPtr<UMaterialInterface>> PuddleDecals;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Props", meta=(ClampMin="0"))
	int32 PuddlesPerPad = 5;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Props", meta=(ClampMin="0.5"))
	float PuddleMinMeters = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Props", meta=(ClampMin="0.5"))
	float PuddleMaxMeters = 7.0f;

	/** Where on a pad puddles may sit, as a fraction of the way from the middle to the edge (min, max). Near 1 keeps them at the edge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Props")
	FVector2D PuddleEdgeBand = FVector2D(0.5f, 0.9f);

	/** Emissive material for the small lamp over every warehouse door. Empty: no door lamps. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Props")
	TSoftObjectPtr<UMaterialInterface> DoorLampMaterial;

	/** Door lamp box (width along the wall, depth, height), meters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Props")
	FVector DoorLampSizeMeters = FVector(1.6f, 0.3f, 0.25f);

	/** Every Nth warehouse door gets barrels and a pallet against the wall beside it. 0 turns them off. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Props", meta=(ClampMin="0"))
	int32 DoorPropsEvery = 2;

	/** Ground pads smaller than this on either side get no props or puddles. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Props", meta=(ClampMin="0.0"))
	float PropPadMinMeters = 60.0f;

	/** Wall signs and vending machines. Empty until their textures are checked for logos and text. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Props")
	TArray<TSoftObjectPtr<UStaticMesh>> WallSignMeshes;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Props")
	TSoftObjectPtr<UStaticMesh> VendingMesh;
};
