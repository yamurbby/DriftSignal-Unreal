// Copyright Epic Games, Inc. All Rights Reserved.

#include "DSLookMaterials.h"
#include "DriftSignal.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"

namespace DSLook
{
	const TCHAR* NeonPath = TEXT("/Game/DriftSignal/Materials/M_DS_Neon.M_DS_Neon");
	const TCHAR* WetAsphaltPath = TEXT("/Game/DriftSignal/Materials/M_DS_WetAsphalt.M_DS_WetAsphalt");
	const TCHAR* ConcretePath = TEXT("/Game/DriftSignal/Materials/M_DS_Concrete.M_DS_Concrete");
	const TCHAR* WaterPath = TEXT("/Game/DriftSignal/Materials/M_DS_Water.M_DS_Water");
	const TCHAR* EmissiveColorParam = TEXT("Color");
	const TCHAR* BaseColorParam = TEXT("BaseColor");
	const TCHAR* RoughnessParam = TEXT("Roughness");

	namespace
	{
		const TCHAR* EngineEmissivePath = TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial");
		const TCHAR* EngineBasicShapePath = TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial");
	}

	UMaterialInterface* LoadOptionalMaterial(const TCHAR* ObjectPath)
	{
		const FString PackageName = FPackageName::ObjectPathToPackageName(FString(ObjectPath));
		if (!FPackageName::DoesPackageExist(PackageName))
		{
			return nullptr;
		}
		return LoadObject<UMaterialInterface>(nullptr, ObjectPath);
	}

	UMaterialInterface* LoadEmissiveMaterial()
	{
		if (UMaterialInterface* Project = LoadOptionalMaterial(NeonPath))
		{
			return Project;
		}
		return LoadObject<UMaterialInterface>(nullptr, EngineEmissivePath);
	}

	UMaterialInterface* LoadLitMaterial(const TCHAR* ObjectPath)
	{
		if (UMaterialInterface* Project = LoadOptionalMaterial(ObjectPath))
		{
			return Project;
		}
		return LoadBasicMaterial();
	}

	UMaterialInterface* LoadBasicMaterial()
	{
		return LoadObject<UMaterialInterface>(nullptr, EngineBasicShapePath);
	}
}
