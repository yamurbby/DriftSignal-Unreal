# Asset registry

Every external asset used by DRIFT//SIGNAL is listed here before it is imported. Template content that shipped with the Unreal Vehicle template is Epic sample content under the engine EULA; it is not re-listed row by row.

Source for every row is Fab (fab.com), added through the Fab plugin on 2026-11-18. No pack ships a license file inside its folder; "kontrol edilmeli" means the license on the Fab listing page still has to be read and noted here before a public build. Megascans are under the Fab Standard License as of the November 2026 free-again announcement.

Triangle counts and texture sizes are read from each .uasset header (asset registry tags `Triangles`, `Dimensions`), not from the editor. Megascans 3D meshes are Nanite, so their count is the fallback mesh. Textures larger than 2048 are capped to 2048 on Windows by `Config/DefaultDeviceProfiles.ini`; the source files keep their size. Third-party packs stay on the owner's machine only: `.gitignore` excludes `Content/Fab/`, `Content/Factory_Pack_V1/`, `Content/JVAD3D_SimpleWaterPuddles/`, and `Content/Wooden_Pallet/` (decision 2026-11-20). They need their own backup. A clone without them builds and shows the graybox. A packaged build has to be made on a machine that has them. A new pack that lands outside these folders must be added to `.gitignore` before the next commit.

| Name | Author | License | Folder (Content/) | Meshes, triangles (LOD0) | Textures | Use | Import status |
|---|---|---|---|---|---|---|---|
| Factory Pack Vol.1 | MeikWModels | Fab listing license, kontrol edilmeli | `Factory_Pack_V1` | 151 meshes, max 17,128, total 211,328 | 97x 4096x4096, 19x 2048x2048, 9x 4096x2048, 8x 1619x1619, 4x 4096x3142, 2x 2725x1598 | Hall (SM_full_hall), container (SM__Container), barrel (SM_barrel_1) | Saved in Content, not in git |
| Simple Water Puddles (Free) | JVAD3D Models | Fab listing license, kontrol edilmeli | `JVAD3D_SimpleWaterPuddles` | none | 8x 4096x4096, 1x 1920x1920 | Puddle decals MI_..._A to H | Saved in Content, not in git |
| Free - Warehouse Wooden Pallet | AshenCut | Fab listing license, kontrol edilmeli | `Wooden_Pallet` | 1 meshes, max 2,156, total 2,156 | 4x 2048x2048 | Pallet stacks | Saved in Content, not in git |
| Asphalt Fresh | Quixel Megascans | Fab Standard License (Megascans) | `Fab/Megascans/Surfaces/Asphalt_Fresh_sfrofg0a` | none | 3x 8192x8192 | Road surface | Saved in Content, not in git |
| Airfield Concrete Floor | Quixel Megascans | Fab Standard License (Megascans) | `Fab/Megascans/Surfaces/Airfield_Concrete_Floor_tlpmfakl` | none | 3x 8192x8192 | Pad surface | Saved in Content, not in git |
| Concrete Floor | Quixel Megascans | Fab Standard License (Megascans) | `Fab/Megascans/Surfaces/Concrete_Floor_ucenbgdg` | none | 3x 8192x8192 | Ground surface | Saved in Content, not in git |
| Rock Cliff | Quixel Megascans | Fab Standard License (Megascans) | `Fab/Megascans/Surfaces/Rock_Cliff_xccibbi` | none | 3x 8192x8192 | Hill pillars | Saved in Content, not in git |
| Modular Metal Guardrail | Quixel Megascans | Fab Standard License (Megascans) | `Fab/Megascans/3D/Modular_Metal_Guardrail_uh1kbcxga` | 1 meshes, max 1,630, total 1,630 | 3x 8192x8192 | Hill and raised pad rails | Saved in Content, not in git |
| Modular Metal Guardrail End - Piece | Quixel Megascans | Fab Standard License (Megascans) | `Fab/Megascans/3D/Modular_Metal_Guardrail_End_-_Piece_uh1kbgxga` | 1 meshes, max 2,320, total 2,320 | 3x 8192x8192 | Not placed yet | Saved in Content, not in git |
| Concrete Barrier | Quixel Megascans | Fab Standard License (Megascans) | `Fab/Megascans/3D/Concrete_Barrier_ubitfhtfa` | 1 meshes, max 2,812, total 2,812 | 3x 8192x8192 | Pier water side | Saved in Content, not in git |
| Granite Bollard | Quixel Megascans | Fab Standard License (Megascans) | `Fab/Megascans/3D/Granite_Bollard_tkkgfaxhx` | 1 meshes, max 4,666, total 4,666 | 3x 8192x8192 | Pier | Saved in Content, not in git |
| Metal Bollard | Quixel Megascans | Fab Standard License (Megascans) | `Fab/Megascans/3D/Metal_Bollard_uioiajafa` | 1 meshes, max 1,562, total 1,562 | 3x 8192x8192 | Pier | Saved in Content, not in git |
| Free Street Lights Pack 01 | Sat Productions | Fab listing license, kontrol edilmeli | `Fab/Free_Street_Lights_Pack_01` | 10 meshes, max 3,728, total 20,238 | none | Street lights (Street_Light_A_01) | Saved in Content, not in git |
| Jersey Barrier | ValentinB | Fab listing license, kontrol edilmeli | `Fab/Jersey_Barrier` | 4 meshes, max 28,872, total 33,770 | none | Not placed yet | Saved in Content, not in git |
| Chain Link Fence | ashton3ddesigns | Fab listing license, kontrol edilmeli | `Fab/Chain_Link_Fence` | 1 meshes, max 347,680, total 347,680 | 3x 2048x2048 | Not placed: 347,680 triangles in one mesh | Saved in Content, not in git |
| FREE Lowpoly Barrels Set | Gamefruit | Fab listing license, kontrol edilmeli | `Fab/FREE_Lowpoly_Barrels_Set` | 1 meshes, max 3,848, total 3,848 | 12x 2048x2048 | Not placed: all barrels are one 58 x 369 m mesh | Saved in Content, not in git |
| Dirty leaking concrete wall | SKRUNDA | Fab listing license, kontrol edilmeli | `Fab/Dirty_leaking_concrete_wall` | 1 meshes, max 11,992, total 11,992 | 2x 8192x8192 | Not placed yet | Saved in Content, not in git |
| Neon Signs | Aroba | Fab listing license, kontrol edilmeli | `Fab/Neon_Signs` | 1 meshes, max 46,994, total 46,994 | 12x 4096x4096 | Not placed: text in the texture needs checking | Saved in Content, not in git |
| Cyberpunk animated japanese LED neon sign | YD Visual | Fab listing license, kontrol edilmeli | `Fab/Cyberpunk_animated_japanese_LED_neon_sign` | 2 meshes, max 296, total 328 | 16x 256x512 | Not placed: Japanese text, skeletal mesh | Saved in Content, not in git |
| Vending Machine 2 LOWPOLY | sixonetwo | Fab listing license, kontrol edilmeli | `Fab/Vending_Machine_2_LOWPOLY` | 1 meshes, max 163, total 163 | 4x 2048x2048 | Not placed: texture not checked for logos | Saved in Content, not in git |
| Modular Industrial Hall Shell | Spec3D | kontrol edilmeli | - | - | - | Planned | Not in the project |
| Shipping Container PBR (UE5 SAMPLE) | Sayantan Biswas | kontrol edilmeli | - | - | - | Planned | Not in the project |
| Containers | Lucas Leme Presoto | kontrol edilmeli | - | - | - | Planned | Not in the project |
| Freight shipping container - Rusted | Sousinho Games | kontrol edilmeli | - | - | - | Planned | Not in the project |
| Rusty Metal Barrel | Quixel Megascans | kontrol edilmeli | - | - | - | Planned | Not in the project |

## Setting up the project on a new computer

The packs are not in git. After cloning, the game builds and runs as a plain graybox. To get the models back, add these packs from Fab into the project. Folders must match exactly: `UDSDistrictDressing` looks for the assets by path, and an asset in a different folder is treated as missing.

1. Clone the repo, build `DriftSignalEditor` (see `CLAUDE.md`), open `DriftSignal.uproject`.
2. Open **Window → Fab**, sign in with the same Epic account (the packs are already in that account's Fab library).
3. Add each pack below with **Add to Project**. For Megascans pick the 2K quality if the plugin offers it (8K works too; the Windows profile caps it at 2048 at runtime, but it takes about 800 MB of disk per asset).
4. When everything is in: Content Browser → right-click `Content` → **Save All**. Unsaved imports only live in `Saved/Autosaves` and are lost on close.
5. Check: `git status` should show none of these folders. If a pack landed somewhere else, move it in the editor (right-click → Move) to the folder below, or add its folder to `.gitignore` and to the dressing asset.

| Pack on Fab | Author | Must end up in (Content/) | Used for |
|---|---|---|---|
| Factory Pack Vol.1 | MeikWModels | `Factory_Pack_V1/` | Halls, container, barrel |
| Simple Water Puddles (Free) | JVAD3D Models | `JVAD3D_SimpleWaterPuddles/` | Puddle decals |
| Free - Warehouse Wooden Pallet | AshenCut | `Wooden_Pallet/` | Pallet stacks |
| Asphalt Fresh (Megascans) | Quixel | `Fab/Megascans/Surfaces/Asphalt_Fresh_sfrofg0a/` | Roads |
| Airfield Concrete Floor (Megascans) | Quixel | `Fab/Megascans/Surfaces/Airfield_Concrete_Floor_tlpmfakl/` | Drift pads |
| Concrete Floor (Megascans) | Quixel | `Fab/Megascans/Surfaces/Concrete_Floor_ucenbgdg/` | Ground |
| Rock Cliff (Megascans) | Quixel | `Fab/Megascans/Surfaces/Rock_Cliff_xccibbi/` | Hill pillars |
| Modular Metal Guardrail (Megascans) | Quixel | `Fab/Megascans/3D/Modular_Metal_Guardrail_uh1kbcxga/` | Hill rails |
| Modular Metal Guardrail End - Piece (Megascans) | Quixel | `Fab/Megascans/3D/Modular_Metal_Guardrail_End_-_Piece_uh1kbgxga/` | Not placed yet |
| Concrete Barrier (Megascans) | Quixel | `Fab/Megascans/3D/Concrete_Barrier_ubitfhtfa/` | Pier |
| Granite Bollard (Megascans) | Quixel | `Fab/Megascans/3D/Granite_Bollard_tkkgfaxhx/` | Pier |
| Metal Bollard (Megascans) | Quixel | `Fab/Megascans/3D/Metal_Bollard_uioiajafa/` | Pier |
| Free Street Lights Pack 01 | Sat Productions | `Fab/Free_Street_Lights_Pack_01/` | Street lights |
| Jersey Barrier | ValentinB | `Fab/Jersey_Barrier/` | Not placed yet |
| Chain Link Fence | ashton3ddesigns | `Fab/Chain_Link_Fence/` | Not placed (too heavy) |
| FREE Lowpoly Barrels Set | Gamefruit | `Fab/FREE_Lowpoly_Barrels_Set/` | Not placed |
| Dirty leaking concrete wall | SKRUNDA | `Fab/Dirty_leaking_concrete_wall/` | Not placed yet |
| Neon Signs | Aroba | `Fab/Neon_Signs/` | Not placed (text to check) |
| Cyberpunk animated japanese LED neon sign | YD Visual | `Fab/Cyberpunk_animated_japanese_LED_neon_sign/` | Not placed (text to check) |
| Vending Machine 2 LOWPOLY | sixonetwo | `Fab/Vending_Machine_2_LOWPOLY/` | Not placed (logos to check) |

The Fab plugin also creates `Fab/Materials/`, `Fab/MaterialFunctions/`, `Fab/MaterialParameterCollection/`, and `Fab/Textures/`. The Megascans materials need them; they come back with the first Megascans import.

Only the first 13 rows are needed for the current look. The rest can be skipped on a new machine until they are placed.

Planned, not in the project yet (add the rows above when imported): Modular Industrial Hall Shell (Spec3D), Shipping Container PBR (UE5 SAMPLE) (Sayantan Biswas), Containers (Lucas Leme Presoto), Freight shipping container - Rusted (Sousinho Games), Rusty Metal Barrel (Megascans).
