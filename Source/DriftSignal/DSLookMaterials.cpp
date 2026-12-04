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
		// In the editor, skip a missing package quietly. A cooked game always tries the load: the existence check is
		// only a shortcut, and when it is wrong there the whole look falls back to engine materials.
		const FString PackageName = FPackageName::ObjectPathToPackageName(FString(ObjectPath));
		if (!FPlatformProperties::RequiresCookedData() && !FPackageName::DoesPackageExist(PackageName))
		{
			return nullptr;
		}
		UMaterialInterface* Loaded = LoadObject<UMaterialInterface>(nullptr, ObjectPath);
		if (Loaded == nullptr)
		{
			UE_LOG(LogDriftSignal, Warning, TEXT("Look material %s did not load; using the engine fallback."), ObjectPath);
		}
		return Loaded;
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
