// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSDistrictDressing.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

namespace DSDressingPaths
{
	// Folders as the Fab plugin and the pack authors placed them. See Documentation/ASSET_REGISTRY.md.
	const TCHAR* Asphalt = TEXT("/Game/Fab/Megascans/Surfaces/Asphalt_Fresh_sfrofg0a/Raw/sfrofg0a_tier_0/Materials/MI_sfrofg0a.MI_sfrofg0a");
	const TCHAR* Airfield = TEXT("/Game/Fab/Megascans/Surfaces/Airfield_Concrete_Floor_tlpmfakl/Raw/tlpmfakl_tier_0/Materials/MI_tlpmfakl.MI_tlpmfakl");
	const TCHAR* ConcreteFloor = TEXT("/Game/Fab/Megascans/Surfaces/Concrete_Floor_ucenbgdg/Raw/ucenbgdg_tier_0/Materials/MI_ucenbgdg.MI_ucenbgdg");
	const TCHAR* RockCliff = TEXT("/Game/Fab/Megascans/Surfaces/Rock_Cliff_xccibbi/Raw/xccibbi_tier_0/Materials/MI_xccibbi.MI_xccibbi");
	const TCHAR* Hall = TEXT("/Game/Factory_Pack_V1/Meshes/SM_full_hall.SM_full_hall");
	const TCHAR* FactoryContainer = TEXT("/Game/Factory_Pack_V1/Meshes/SM__Container.SM__Container");
	const TCHAR* Guardrail = TEXT("/Game/Fab/Megascans/3D/Modular_Metal_Guardrail_uh1kbcxga/Raw/SM_uh1kbcxga_tier_0/StaticMeshes/SM_uh1kbcxga_tier_0.SM_uh1kbcxga_tier_0");
	const TCHAR* ConcreteBarrier = TEXT("/Game/Fab/Megascans/3D/Concrete_Barrier_ubitfhtfa/Raw/ubitfhtfa_tier_0/StaticMeshes/ubitfhtfa_tier_0.ubitfhtfa_tier_0");
	const TCHAR* GraniteBollard = TEXT("/Game/Fab/Megascans/3D/Granite_Bollard_tkkgfaxhx/Raw/tkkgfaxhx_tier_0/StaticMeshes/tkkgfaxhx_tier_0.tkkgfaxhx_tier_0");
	const TCHAR* MetalBollard = TEXT("/Game/Fab/Megascans/3D/Metal_Bollard_uioiajafa/Raw/uioiajafa_tier_0/StaticMeshes/uioiajafa_tier_0.uioiajafa_tier_0");
	const TCHAR* StreetLight = TEXT("/Game/Fab/Free_Street_Lights_Pack_01/Street_Light_A_01.Street_Light_A_01");
	const TCHAR* FactoryBarrel = TEXT("/Game/Factory_Pack_V1/Meshes/SM_barrel_1.SM_barrel_1");
	const TCHAR* Pallet = TEXT("/Game/Wooden_Pallet/StaticMesh/SM_Wooden_Pallet.SM_Wooden_Pallet");
}

UDSDistrictDressing::UDSDistrictDressing()
{
	using namespace DSDressingPaths;

	RoadSurface = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(Asphalt));
	PadSurface = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(Airfield));
	GroundSurface = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(ConcreteFloor));
	PillarSurface = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(RockCliff));

	HallMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(Hall));
	// The Hall Shell and the three container packs were not imported yet; add their meshes here when they are.
	ContainerMeshes.Add(TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(FactoryContainer)));
	GuardrailMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(Guardrail));
	PierBarrierMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(ConcreteBarrier));
	BollardMeshes.Add(TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(GraniteBollard)));
	BollardMeshes.Add(TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(MetalBollard)));
	StreetLightMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(StreetLight));

	BarrelMeshes.Add(TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(FactoryBarrel)));
	PalletMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(Pallet));
	for (TCHAR Letter = TEXT('A'); Letter <= TEXT('H'); ++Letter)
	{
		PuddleDecals.Add(TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(FString::Printf(
			TEXT("/Game/JVAD3D_SimpleWaterPuddles/Materials/MI_JVAD3D_SimpleWaterPuddles_%c.MI_JVAD3D_SimpleWaterPuddles_%c"), Letter, Letter))));
	}
}
