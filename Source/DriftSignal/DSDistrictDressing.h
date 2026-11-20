// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DSDistrictDressing.generated.h"

class UMaterialInterface;
class UStaticMesh;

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

	// Models

	/** Placed in tiles over every warehouse box. Window bands, pilasters, and doors are skipped while this loads. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Models")
	TSoftObjectPtr<UStaticMesh> HallMesh;

	/** One is picked per container slot with a fixed pattern. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Models")
	TArray<TSoftObjectPtr<UStaticMesh>> ContainerMeshes;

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

	/** Ground pads smaller than this on either side get no props or puddles. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Props", meta=(ClampMin="0.0"))
	float PropPadMinMeters = 60.0f;

	/** Wall signs and vending machines. Empty until their textures are checked for logos and text. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Props")
	TArray<TSoftObjectPtr<UStaticMesh>> WallSignMeshes;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Props")
	TSoftObjectPtr<UStaticMesh> VendingMesh;
};
