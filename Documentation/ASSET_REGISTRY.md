# Asset registry

Every external asset used by DRIFT//SIGNAL is listed here before it is imported. Template content that shipped with the Unreal Vehicle template is Epic sample content under the engine EULA; it is not re-listed row by row.

Source for every row is Fab (fab.com), added through the Fab plugin on 2026-11-18. No pack ships a license file inside its folder; "kontrol edilmeli" means the license on the Fab listing page still has to be read and noted here before a public build. Megascans are under the Fab Standard License as of the November 2026 free-again announcement.

Triangle counts and texture sizes are read from each .uasset header (asset registry tags `Triangles`, `Dimensions`), not from the editor. Megascans 3D meshes are Nanite, so their count is the fallback mesh. Textures larger than 2048 are capped to 2048 on Windows by `Config/DefaultDeviceProfiles.ini`; the source files keep their size. Third-party packs stay on the owner's machine only: `.gitignore` excludes `Content/Fab/`, `Content/Factory_Pack_V1/`, `Content/JVAD3D_SimpleWaterPuddles/`, `Content/Wooden_Pallet/`, `Content/Sayantan/`, and `Content/Spec3d_IndustrialHall/` (decision 2026-11-20). They need their own backup. A clone without them builds and shows the graybox. A packaged build has to be made on a machine that has them. A new pack that lands outside these folders must be added to `.gitignore` before the next commit.

| Name | Author | License | Folder (Content/) | Meshes, triangles (LOD0) | Textures | Use | Import status |
|---|---|---|---|---|---|---|---|
| Factory Pack Vol.1 | MeikWModels | Fab listing license, kontrol edilmeli | `Factory_Pack_V1` | 151 meshes, max 17,128, total 211,328 | 97x 4096x4096, 19x 2048x2048, 9x 4096x2048, 8x 1619x1619, 4x 4096x3142, 2x 2725x1598 | Fallback hall (SM_full_hall) when the Hall Shell is missing; container and barrel no longer used | Saved in Content, not in git |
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
| Free Street Lights Pack 01 | Sat Productions | Fab listing license, kontrol edilmeli | `Fab/Free_Street_Lights_Pack_01` | 10 meshes, max 3,728, total 20,238 | none | Street lights (Street_Light_A_05, bulb slot emissive) | Saved in Content, not in git |
| Jersey Barrier | ValentinB | Fab listing license, kontrol edilmeli | `Fab/Jersey_Barrier` | 4 meshes, max 28,872, total 33,770 | none | Not placed yet | Saved in Content, not in git |
| Chain Link Fence | ashton3ddesigns | Fab listing license, kontrol edilmeli | `Fab/Chain_Link_Fence` | 1 meshes, max 347,680, total 347,680 | 3x 2048x2048 | Not placed: 347,680 triangles in one mesh | Saved in Content, not in git |
| FREE Lowpoly Barrels Set | Gamefruit | Fab listing license, kontrol edilmeli | `Fab/FREE_Lowpoly_Barrels_Set` | 1 meshes, max 3,848, total 3,848 | 12x 2048x2048 | Not placed: all barrels are one 58 x 369 m mesh | Saved in Content, not in git |
| Dirty leaking concrete wall | SKRUNDA | Fab listing license, kontrol edilmeli | `Fab/Dirty_leaking_concrete_wall` | 1 meshes, max 11,992, total 11,992 | 2x 8192x8192 | Not placed yet | Saved in Content, not in git |
| Neon Signs | Aroba | Fab listing license, kontrol edilmeli | `Fab/Neon_Signs` | 1 meshes, max 46,994, total 46,994 | 12x 4096x4096, capped to 2048 in the editor (MaxTextureSize) | Placed on two warehouse walls. Text read 2026-11-21: 泰格里斯 x2 (Chinese for "Tigris"), 抽煙 ("smoking"), one mirrored unclear sign. Owner approved use 2026-11-22. Salmon/pink: kept away from signals | Saved in Content, not in git |
| Cyberpunk animated japanese LED neon sign | YD Visual | Fab listing license, kontrol edilmeli | `Fab/Cyberpunk_animated_japanese_LED_neon_sign` | 2 meshes, max 296, total 328 | 16x 256x512 | Placed as a level actor (animated skeletal LED + static frame). First frame reads 居酒屋 (izakaya, Japanese pub); other 15 frames not read. Owner approved use 2026-11-22 | Saved in Content, not in git |
| Vending Machine 2 LOWPOLY | sixonetwo | Fab listing license, kontrol edilmeli | `Fab/Vending_Machine_2_LOWPOLY` | 1 meshes, max 163, total 163 | 4x 2048x2048 | Placed by the parking lot and Warehouse west 2. Front reads "BLUE UP" (looks invented; no known brand). Owner approved use 2026-11-22 | Saved in Content, not in git |
| Modular Industrial Hall Shell | Spec3D | Fab listing license, kontrol edilmeli (listing is flagged "Generated with AI: Yes") | `Spec3d_IndustrialHall` | 55 meshes, max 950, total 13,672 | 138x 512, 135x 1024, 104x 2048 | Warehouse cladding: ribbed wall, plinth, corner trim, eaves, roller door, roof plates | Saved in Content, git-ignored |
| Shipping Container PBR (UE5 SAMPLE) | Sayantan Biswas | Fab listing license, kontrol edilmeli | `Sayantan` | 2 meshes: SM_Container40F 12,344, SM_Container20F 10,004 | 7x 2048x2048, 3x 256x256 | Yard: 40 ft per slot or two 20 ft, blue and beige paint. Small ID markings only | Saved in Content, git-ignored |
| Containers | Lucas Leme Presoto | Fab listing license, kontrol edilmeli | `Fab/Containers` | 1 mesh, 37,248 (six 20 ft containers merged, 17.4 x 6.1 x 2.6 m) | 11x 2048x2048 | Dock group near the pier, own size. No logos seen | Saved in Content, git-ignored |
| Freight shipping container - Rusted | Sousinho Games | Fab listing license, kontrol edilmeli | `Fab/Freight_shipping_container_-_Rusted` | 1 mesh, 11,098 (12.9 x 6.7 x 5.9 m) | 6x 4096x4096, 3x 2048x2048 | Two at the dock, own size. Large white markings on the side, not readable at thumbnail size: check | Saved in Content, git-ignored |
| Rusty Metal Barrel | Quixel Megascans | Fab Standard License (Megascans) | `Fab/Megascans/3D/Rusty_Metal_Barrel_teraccgda` | 1 mesh, 3,348 (Nanite) | 3x 8192x8192 | Barrels in pad corners | Saved in Content, git-ignored |

## Generated audio (fal.ai)

Generated 2026-11-25 on fal.ai with the owner's account. Prompts, settings and source URLs are in `AUDIO_PLAN.md`. License: each model page shows fal's "Commercial use" label, but fal's terms do not say who owns the output. That is fine for the gift build. Get written confirmation from fal support before a paid itch.io release. Source files are in `RawAudio/` (git LFS), outside `Content/` so the editor does not import them by itself. Imported 2026-11-25 by the editor's content-folder auto-import (copies in `Content/DriftSignal/Audio/`, git-ignored; only the `.uasset` files are tracked). Music assets loop with Virtualization Mode Play When Silent.

| File (`RawAudio/`) | Model | Format | Length, loudness (mean / peak) | Use | Import status |
|---|---|---|---|---|---|
| `Music_Main.wav` | CassetteAI music-generator | WAV 16-bit 44.1 kHz stereo | 120.0 s, -17.7 / -2.1 dB | Full mix, reference | Imported to `/Game/DriftSignal/Audio/SW_<name>` |
| `Stem_Other.wav` | Demucs htdemucs_6s on Music_Main | same | 120.0 s, -30.2 / -9.2 dB | Music layer: pads and texture | Imported to `/Game/DriftSignal/Audio/SW_<name>` |
| `Stem_Bass.wav` | same | same | 120.0 s, -21.1 / -8.3 dB | Music layer | Imported to `/Game/DriftSignal/Audio/SW_<name>` |
| `Stem_Drums.wav` | same | same | 120.0 s, -24.8 / -4.4 dB | Music layer | Imported to `/Game/DriftSignal/Audio/SW_<name>` |
| `Stem_Piano.wav` | same | same | 120.0 s, -25.5 / -11.2 dB | Music layer | Imported to `/Game/DriftSignal/Audio/SW_<name>` |
| `Voice_FirstContact.mp3` | ElevenLabs TTS multilingual v2, voice Brian | MP3 128 kbps 44.1 kHz mono | 3.8 s, -23.9 / -5.7 dB | Clear audio, First Contact | Imported to `/Game/DriftSignal/Audio/SW_<name>` |
| `Voice_HarborStatic.mp3` | same | same | 3.7 s, -24.1 / -6.6 dB | Clear audio, Harbor Static | Imported to `/Game/DriftSignal/Audio/SW_<name>` |
| `Voice_ConcreteEcho.mp3` | same | same | 3.5 s, -23.3 / -3.1 dB | Clear audio, Concrete Echo | Imported to `/Game/DriftSignal/Audio/SW_<name>` |
| `Voice_Switchback.mp3` | same | same | 2.9 s, -23.7 / -6.4 dB | Clear audio, Switchback | Imported to `/Game/DriftSignal/Audio/SW_<name>` |
| `Voice_LastTransmission.mp3` | same | same | 8.9 s, -24.1 / -4.4 dB | Clear audio, LAST TRANSMISSION (gift and public build) | Imported to `/Game/DriftSignal/Audio/SW_<name>` |

Not downloaded: the vocals stem (the track is instrumental). Downloaded, then deleted: the guitar stem, which measured -63.9 dB mean and -26.2 dB peak, so it is nearly silent. Loudness was measured with ffmpeg `volumedetect`. Nobody on the coding side has listened to these files.

## Setting up the project on a new computer

The packs are not in git. After cloning, the game builds and runs as a plain graybox. To get the models back, add these packs from Fab into the project. Folders must match exactly: `UDSDistrictDressing` looks for the assets by path, and an asset in a different folder is treated as missing.

1. Clone the repo, build `DriftSignalEditor` (see `CLAUDE.md`), open `DriftSignal.uproject`.
2. Open **Window → Fab**, sign in with the same Epic account (the packs are already in that account's Fab library).
3. Add each pack below with **Add to Project**. For Megascans pick the 2K quality if the plugin offers it (8K works too; the Windows profile caps it at 2048 at runtime, but it takes about 800 MB of disk per asset).
4. When everything is in: Content Browser → right-click `Content` → **Save All**. Unsaved imports only live in `Saved/Autosaves` and are lost on close.
5. Check: `git status` should show none of these folders. If a pack landed somewhere else, move it in the editor (right-click → Move) to the folder below, or add its folder to `.gitignore` and to the dressing asset.

| Pack on Fab | Author | Must end up in (Content/) | Used for |
|---|---|---|---|
| Factory Pack Vol.1 | MeikWModels | `Factory_Pack_V1/` | Fallback hall only |
| Simple Water Puddles (Free) | JVAD3D Models | `JVAD3D_SimpleWaterPuddles/` | Puddle decals |
| Free - Warehouse Wooden Pallet | AshenCut | `Wooden_Pallet/` | Pallet stacks |
| Modular Industrial Hall Shell | Spec3D | `Spec3d_IndustrialHall/` | Warehouses |
| Shipping Container PBR (UE5 SAMPLE) | Sayantan Biswas | `Sayantan/` | Container yard |
| Containers | Lucas Leme Presoto | `Fab/Containers/` | Dock container group |
| Freight shipping container - Rusted | Sousinho Games | `Fab/Freight_shipping_container_-_Rusted/` | Dock containers |
| Rusty Metal Barrel (Megascans) | Quixel | `Fab/Megascans/3D/Rusty_Metal_Barrel_teraccgda/` | Pad barrels |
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
| Neon Signs | Aroba | `Fab/Neon_Signs/` | Wall signs (PlacedProps) |
| Cyberpunk animated japanese LED neon sign | YD Visual | `Fab/Cyberpunk_animated_japanese_LED_neon_sign/` | Wall LED sign (level actor) |
| Vending Machine 2 LOWPOLY | sixonetwo | `Fab/Vending_Machine_2_LOWPOLY/` | Vending machines (PlacedProps) |

The Fab plugin also creates `Fab/Materials/`, `Fab/MaterialFunctions/`, `Fab/MaterialParameterCollection/`, and `Fab/Textures/`. The Megascans materials need them; they come back with the first Megascans import.

The current look needs the first 18 rows. The rest can be skipped on a new machine until they are placed.


## Generated art (Gemini)

Generated 2026-12-02 by the owner with Google Gemini from a prompt asking for an original graphic with no text, logos, brands, or characters. Original files: the owner's chat attachments; converted copies in `RawArt/` (git LFS). License: AI output generated by the owner; check Google's terms for the generated-image use before a paid itch.io release.

| File (`RawArt/`) | Content | Format | Use | Import status |
|---|---|---|---|---|
| `T_Livery_Side.png` | White tribal blade graphic on black, side view | PNG 8-bit gray, 2048 x 512 (scaled from 2000 x 496 WebP) | Side livery mask in `M_DS_CarBody` | Imported to `/Game/DriftSignal/Textures/T_Livery_Side` through MCP |
| `T_Livery_Hood.png` | Symmetric white V graphic on black, top view | PNG 8-bit gray, 1024 x 1024 | Hood livery mask in `M_DS_CarBody` | Imported to `/Game/DriftSignal/Textures/T_Livery_Hood` through MCP |

## Fonts

| Name | Author | License | Source | Files | Use | Import status |
|---|---|---|---|---|---|---|
| Exo 2 (Regular, Bold, Black Italic) | Natanael Gama | SIL Open Font License 1.1 | Google Fonts | `RawAssets/Fonts/Exo2-*.ttf` | `DS_Display`: logo, menu, numbers, text | Imported by the owner to `Content/DriftSignal/UI/Fonts` |
| Share Tech Mono | Carrois Apostrophe | SIL Open Font License 1.1 | Google Fonts | `RawAssets/Fonts/ShareTechMono-Regular.ttf` | `DS_Mono`: small labels, key hints | Imported by the owner to `Content/DriftSignal/UI/Fonts` |

The OFL license texts are `RawAssets/Fonts/OFL-Exo2.txt` and `OFL-ShareTechMono.txt`; `Tools/package_win64.bat` copies them into `Licenses` next to the packaged exe.
