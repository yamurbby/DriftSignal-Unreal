// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "DSDistrictDresser.generated.h"

class ADSGrayboxBuilder;
class UDecalComponent;
class UDSDistrictDressing;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;
struct FDSPartBox;

/**
 * Puts imported models and surfaces where ADSGrayboxBuilder put its boxes. Reads the builder's part
 * boxes, pads, roads, signals, and lamp spots after the builder has built them. Every model goes into
 * one instanced mesh per asset. A replaced box part is hidden but keeps its collision, so driving
 * does not depend on how a third-party mesh was collided. A missing asset leaves the box visible.
 */
UCLASS(ClassGroup=(DriftSignal))
class UDSDistrictDresser : public USceneComponent
{
	GENERATED_BODY()

public:

	UDSDistrictDresser();

	/** Removes everything this component made. The builder's boxes are left as they are. */
	void Clear();

	/** Clears, then dresses from the builder's current geometry. */
	void Rebuild(ADSGrayboxBuilder& Builder, const UDSDistrictDressing& Dressing);

	/** True when the hall mesh is in the project, so the builder can skip facade boxes. */
	static bool WillReplaceBuildings(const UDSDistrictDressing& Dressing);

protected:

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> MeshComponents;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UDecalComponent>> Decals;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> SurfaceMaterials;

	/** Hidden unit cubes that give props without trusted collision a solid box. */
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> PropCollision;

	TMap<TPair<UStaticMesh*, UMaterialInterface*>, UInstancedStaticMeshComponent*> ComponentByAsset;

	UInstancedStaticMeshComponent* GetComponent(UStaticMesh* Mesh, UMaterialInterface* Material, bool bCastShadow);
	void AddInstance(UStaticMesh* Mesh, UMaterialInterface* Material, const FTransform& LocalCm, bool bCastShadow);
	void AddCollisionBox(UStaticMesh* Mesh, const FTransform& LocalCm);

	/** Scales Mesh to fill a box. With bAlignLong the mesh's longer horizontal side follows the box's. */
	static FTransform FitToBox(const UStaticMesh& Mesh, const FDSPartBox& Box, bool bAlignLong);

	void DressSurfaces(ADSGrayboxBuilder& Builder, const UDSDistrictDressing& Dressing);
	void DressBuildings(ADSGrayboxBuilder& Builder, const UDSDistrictDressing& Dressing);
	/** Clads one warehouse box from the Hall Shell pieces. Returns false when the wall piece is missing. */
	bool DressHallShell(ADSGrayboxBuilder& Builder, const UDSDistrictDressing& Dressing);
	void DressPlacedProps(const UDSDistrictDressing& Dressing);
	void DressContainers(ADSGrayboxBuilder& Builder, const UDSDistrictDressing& Dressing);
	void DressRails(ADSGrayboxBuilder& Builder, const UDSDistrictDressing& Dressing);
	void DressPier(ADSGrayboxBuilder& Builder, const UDSDistrictDressing& Dressing);
	void DressPillars(ADSGrayboxBuilder& Builder, const UDSDistrictDressing& Dressing);
	void DressStreetLights(ADSGrayboxBuilder& Builder, const UDSDistrictDressing& Dressing);
	void DressPads(ADSGrayboxBuilder& Builder, const UDSDistrictDressing& Dressing);

	/** Lays flat tiles over a rectangle. CenterMeters is on the top surface; Rotation is the surface frame. */
	void TileSurface(UMaterialInterface* Material, const FVector& CenterMeters, const FVector2D& SizeMeters,
		const FRotator& Rotation, float TileMeters, float LiftMeters);

	UMaterialInterface* MakeSurfaceMaterial(UMaterialInterface* Base, float Tiling, float MaxRoughness);
};
