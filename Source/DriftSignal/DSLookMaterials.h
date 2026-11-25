// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class UMaterialInterface;

/**
 * Project materials made in the editor (Documentation/EDITOR_STEPS_NIGHT.md). Each one is optional.
 * When an asset is missing, the caller gets the engine fallback so the game still runs.
 */
namespace DSLook
{
	/** Unlit emissive material with a vector parameter "Color". Used with instanced static meshes. */
	extern const TCHAR* NeonPath;
	/** Lit material with a vector parameter "BaseColor" and a low roughness. Roads and ground. */
	extern const TCHAR* WetAsphaltPath;
	/** Lit material with a vector parameter "BaseColor". Walls, curbs, rails, poles. */
	extern const TCHAR* ConcretePath;
	/** Lit material with "BaseColor" and "Roughness" and procedural waves in its world-space normal. The sea. */
	extern const TCHAR* WaterPath;

	/** Parameter names the project materials share with their engine fallbacks. */
	extern const TCHAR* EmissiveColorParam;
	extern const TCHAR* BaseColorParam;
	/** Scalar on M_DS_WetAsphalt and M_DS_Concrete. */
	extern const TCHAR* RoughnessParam;

	/** Loads an asset only when its package exists, so a missing optional material does not log a load error. */
	UMaterialInterface* LoadOptionalMaterial(const TCHAR* ObjectPath);

	/** M_DS_Neon, or the engine EmissiveMeshMaterial when the project asset is missing. Both take "Color". */
	UMaterialInterface* LoadEmissiveMaterial();

	/** Project lit material at ObjectPath, or the engine BasicShapeMaterial. Both take "BaseColor". */
	UMaterialInterface* LoadLitMaterial(const TCHAR* ObjectPath);

	/** The engine BasicShapeMaterial. Takes "BaseColor". */
	UMaterialInterface* LoadBasicMaterial();
}
