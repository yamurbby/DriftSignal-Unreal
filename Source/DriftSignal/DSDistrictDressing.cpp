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
	const TCHAR* RustyBarrel = TEXT("/Game/Fab/Megascans/3D/Rusty_Metal_Barrel_teraccgda/Raw/teraccgda_tier_0/StaticMeshes/teraccgda_tier_0.teraccgda_tier_0");
	const TCHAR* Container40 = TEXT("/Game/Sayantan/Props/Large/Container_FREE/Models/SM_Container40F.SM_Container40F");
	const TCHAR* Container20 = TEXT("/Game/Sayantan/Props/Large/Container_FREE/Models/SM_Container20F.SM_Container20F");
	const TCHAR* ContainerBlue = TEXT("/Game/Sayantan/Props/Large/Container_FREE/Mat_Instances/MI_Container_Blue.MI_Container_Blue");
	const TCHAR* ContainerBeige = TEXT("/Game/Sayantan/Props/Large/Container_FREE/Mat_Instances/MI_Container_Beige.MI_Container_Beige");
	const TCHAR* ContainerRow = TEXT("/Game/Fab/Containers/containers/StaticMeshes/containers.containers");
	const TCHAR* RustedContainer = TEXT("/Game/Fab/Freight_shipping_container_-_Rusted/freight_shipping_container_rusted/StaticMeshes/freight_shipping_container_rusted.freight_shipping_container_rusted");
	const TCHAR* ShellWall = TEXT("/Game/Spec3d_IndustrialHall/Meshes/LightMetal/SM_ShellWallRibbed400x600_01.SM_ShellWallRibbed400x600_01");
	const TCHAR* ShellPlinth = TEXT("/Game/Spec3d_IndustrialHall/Meshes/LightMetal/SM_ShellWallGroundPlinth400x200_01.SM_ShellWallGroundPlinth400x200_01");
	const TCHAR* ShellCorner = TEXT("/Game/Spec3d_IndustrialHall/Meshes/LightMetal/SM_ShellTrimCornerFlashing_400_01.SM_ShellTrimCornerFlashing_400_01");
	const TCHAR* ShellEaves = TEXT("/Game/Spec3d_IndustrialHall/Meshes/LightMetal/SM_ShellRoofEavesCladding_800_01.SM_ShellRoofEavesCladding_800_01");
	const TCHAR* ShellDoor = TEXT("/Game/Spec3d_IndustrialHall/Meshes/LightMetal/SM_ShellDoorRoller600x600_01.SM_ShellDoorRoller600x600_01");
	const TCHAR* ShellRoof = TEXT("/Game/Spec3d_IndustrialHall/Meshes/LightMetal/SM_ShellFloor400x400_01.SM_ShellFloor400x400_01");
}

UDSDistrictDressing::UDSDistrictDressing()
{
	using namespace DSDressingPaths;

	RoadSurface = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(Asphalt));
	PadSurface = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(Airfield));
	GroundSurface = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(ConcreteFloor));
	PillarSurface = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(RockCliff));

	HallWallMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(ShellWall));
	HallPlinthMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(ShellPlinth));
	HallCornerMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(ShellCorner));
	HallEavesMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(ShellEaves));
	HallDoorMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(ShellDoor));
	HallRoofMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(ShellRoof));
	HallMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(Hall));

	// Sayantan's 40 ft container is 12.2 x 2.4 x 2.6 m, almost exactly a yard slot. Factory Pack's is the fallback.
	ContainerMeshes.Add(TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(Container40)));
	ContainerMaterials.Add(TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(ContainerBlue)));
	ContainerMaterials.Add(TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(ContainerBeige)));
	HalfContainerMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(Container20));

	// The row of six 20 ft containers and the rusted container do not fit one slot. They stand at their own
	// size on open ground between Warehouse C and the pier.
	auto Place = [this](const TCHAR* Path, const FVector& Where, float Yaw)
	{
		FDSDressingProp& Prop = PlacedProps.AddDefaulted_GetRef();
		Prop.Mesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(Path));
		Prop.LocationMeters = Where;
		Prop.Yaw = Yaw;
	};
	Place(ContainerRow, FVector(295.0f, -163.0f, 0.0f), 0.0f);
	Place(RustedContainer, FVector(322.0f, -172.0f, 0.0f), 90.0f);
	Place(RustedContainer, FVector(274.0f, -182.0f, 0.0f), 4.0f);
	GuardrailMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(Guardrail));
	PierBarrierMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(ConcreteBarrier));
	BollardMeshes.Add(TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(GraniteBollard)));
	BollardMeshes.Add(TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(MetalBollard)));
	StreetLightMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(StreetLight));
	StreetLightBulbMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/DriftSignal/Materials/MI_DS_LampBulb.MI_DS_LampBulb")));
	DoorLampMaterial = StreetLightBulbMaterial;

	BarrelMeshes.Add(TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(RustyBarrel)));
	PalletMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(Pallet));
	for (TCHAR Letter = TEXT('A'); Letter <= TEXT('H'); ++Letter)
	{
		PuddleDecals.Add(TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(FString::Printf(
			TEXT("/Game/JVAD3D_SimpleWaterPuddles/Materials/MI_JVAD3D_SimpleWaterPuddles_%c.MI_JVAD3D_SimpleWaterPuddles_%c"), Letter, Letter))));
	}
}
