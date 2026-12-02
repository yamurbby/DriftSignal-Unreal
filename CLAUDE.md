# CLAUDE.md — DRIFT//SIGNAL

Instructions for AI coding assistants (Cursor, Claude Code) working in this repo.
Read this file first, every session.

## What this project is
DRIFT//SIGNAL is a small Unreal Engine 5 (C++ + Blueprint) night-time drift game.
Tagline: "Every turn leaves a signal."
Core mechanic — **Signal Lock**: hidden radio transmissions sit around the city. Near one, the radio plays static and the HUD shows a target drift band. Holding a clean drift inside that band raises **Clarity**; at 100% the signal locks → a voice/music fragment plays, a persistent trail is left at the spot, and a music layer is added. There is no points score.

- Gift build deadline: **2026-12-10** (internal target 2026-12-08). Also a public portfolio release on itch.io afterwards.
- Player input: **keyboard only** (gamepad is a later nice-to-have).
- Target hardware: Monster Abra A5 gaming laptop, assume RTX 3050 4 GB laptop GPU until confirmed. 1080p / 60 fps.
- Unreal project & module name: `DriftSignal` (never use `//` in code or paths).
- Engine: **Unreal Engine 5.8** (Epic Launcher build). Compiler: Visual Studio 2026 or 2022 (17.14+) with the "Game development with C++" workload. Cursor/VS Code is the editor, MSVC does the building.
- Vehicle mesh for now: the Vehicle template's car. No ripped game models (e.g. NFS assets) — public build must be license-clean.

Design docs: `Documentation/` (CONCEPT_REVIEW.md, ROADMAP.md, TECHNICAL_ARCHITECTURE.md, M3_GRAYBOX.md, EDITOR_STEPS_NIGHT.md, PACKAGING.md, TEST_PLAN_M3.md, ASSET_REGISTRY.md, CHANGELOG.md, DEVELOPMENT_LOG.md).

## Scope rules (do not expand without the owner's OK)
In: one RWD car, one compact district (port/industrial loop + hillside road), drift assist, Signal Lock, 4–5 signals, adaptive music stems, waveform HUD, minimal menu, Windows packaging.
Out (for now): garage, customization, multiple cars, highway, replay, PCG, World Partition, multiplayer, characters/mocap, points/combo scoring.

## Color rule
- Signals are whitish blue (`SignalColor` in `DA_SignalScan`, `SignalColor` in `[/Script/DriftSignal.DSHUD]`): columns, the ground ring, the HUD's required-band mark, title, frequencies, SIGNAL LOCKED. Owner decision 2026-11-25: no signal orange anywhere.
- Menu screens (owner decision 2026-12-02, from the design references): dark purple and electric blue, with orange (`MenuAccentColor`) as a UI accent only: the logo's "//", the selection arrow, ENTER in key hints, the last signal bar on the final screen. Signals in the world stay whitish blue.
- Locked signals: the column switches off (`bHideColumnWhenLocked`); the ground ring stays in electric blue (`LockedColor`).
- City light is mostly electric blue, with some soft pink/violet neon. Salmon, peach, and warm pink neon are rare accents. The HUD SPIN warning is soft pink (`WarningColor`).

## Keyboard design constraints
- Inputs are digital. Signal Lock uses **3 wide drift-angle bands**: SHALLOW / MID / DEEP (exact degree ranges live in a data asset, not code).
- Steering needs input smoothing/ramping; drift assist is ON by default.

## Architecture rules
- C++ for reusable gameplay logic and anything per-tick (drift detection, assist, clarity). Blueprints for configuration, level wiring, UI layout, VFX/audio hookup.
- Tuning is **data-driven** (UDataAsset / UPrimaryDataAsset). No magic numbers buried in .cpp files. No giant god class.
- Prefer small `UActorComponent`s on the vehicle pawn over one huge pawn class.
- Base vehicle: Chaos Vehicles (`ChaosVehicles` plugin/module). Extend the template's wheeled vehicle pawn rather than rewriting physics.
- Prefix: `DS` for all project C++ types.
- Current gameplay classes (details in `Documentation/TECHNICAL_ARCHITECTURE.md`):
  - `ADSVehiclePawn` — sports-car subclass. Owns tuning, `UDSDriftComponent`, `UDSDriftAssistComponent`, `CarFillLight` (point light on the chase camera arm, lighting channel 1 only; values on `BP_DS_SportsCar`), and `UnderglowLight` (static blue shadowless rect light under the body; values on `BP_DS_SportsCar`).
  - Car look: `BP_DS_SportsCar` `Chassis_Main` slot 1 is `MI_DS_CarBody_Livery` (parent `M_DS_CarBody`, a copy of the template body material with a local-space projected livery: `T_Livery_Side`, `T_Livery_Hood`, `LiveryColor`, `LiveryGlow`, placement rects). The template materials are untouched.
  - `UDSVehicleTuning` — data asset. Do not change saved tuning numbers unless the owner asks.
  - `UDSRecoveryComponent` (on the pawn) — respawn on the nearest road (`ADSGrayboxBuilder::FindNearestRoadPoint`) after a flip (`FlipUpDot`, `FlipSeconds`), a fall below `FallBelowZMeters` (the sea), R (`RespawnKey`), or Backspace (template reset, `DoResetVehicle` overridden). Values in `UDSVehicleTuning`, category Recovery. The template timer flip check is off in `ADSVehiclePawn`.
  - `UDSSkidMarkComponent` (on the pawn) — rubber strips behind the rear wheels while drifting: one world-space instanced mesh per rear wheel (thin engine cube; the engine Plane showed its culled side), ring buffer, values in `UDSDriftFXSettings` (`DA_DriftFX`). Lift must clear the Fab surface tiles (pads sit 3.4 cm above the collision).
  - `UDSTireSmokeComponent` (on the pawn) — smoke puffs from the rear wheels while drifting: a fixed pool (`MaxPuffs`) of camera-facing quads in one world-space instanced mesh, `M_DS_Smoke` (translucent, lit, two-sided; per-instance custom data 0 = fade, through a VertexInterpolator; glow is the material parameter `EmissiveStrength`). Values in `DA_DriftFX` (Smoke); the asset stores tuned values that differ from the C++ defaults.
  - `UDSDriftComponent` / `UDSDriftAssistComponent` — per-tick drift state and assist. The angle controller is the v7 behavior, with later keyboard sustain on top.
  - `FDSClarityMath` — pure clarity step. `FDSSignalRules` — pure last-transmission gating, counts, and ending state.
  - `ADSSignalZone` — sphere, clarity, procedural or asset radio. Seen from afar as a tall glowing light column at the zone center (`bColumnAtCenter`, owner playtest 2026-11-30; off puts it on the rim) (`bColumnMode` in `DA_SignalScan`; off gives the short blinking antenna). Before the scan the boundary shows as a dim dashed ring (`BoundaryPreScanShare`). Entering the zone scans it at once (`bAutoScanOnEnter`, owner decision 2026-11-25): the ground boundary sweeps in, the zone lights come on, and the band shows. With the flag off, the old "E — SCAN" prompt and E (`BeginScan`) apply. Clarity only rises after a scan. An unlocked last transmission refuses the scan while other signals are open, and the panel shows `WeakSignalPrompt` ("SIGNAL TOO WEAK — LOCK N MORE"). Locked zones stay lit in blue. Look and timing: `UDSSignalScanSettings` (`DA_SignalScan`, set on the builder).
  - `UDSSignalSubsystem` — world subsystem. Save slot `DriftSignalSignals`. One load per world.
  - `UDSProceduralRadio` — game-thread PCM into `USoundWaveProcedural`.
  - Lock fragment: `UDSSignalData::LockFragment` plays once, not spatialized, on a new lock (radio filter and volume in `DA_SignalScan`, Audio). The graybox signals get theirs from the builder's `Signals[].LockFragment` (`SW_Voice_*`).
  - `ADSMusicDirector` / `UDSMusicSettings` — adaptive music. `DS_MusicDirector` in Graybox with `DA_Music`: four stems (`SW_Stem_Other/Bass/Drums/Piano`), one more per lock, ducked inside open zones and under a fragment, faded out under the ending screen (`EndingShare`). Stem assets must loop with Virtualization Mode Play When Silent.
  - `ADSGrayboxBuilder` — district meshes, pads, street lamp meshes, blue neon strips, plus five runtime signals. Place it at the origin.
  - `UDSDistrictDresser` / `UDSDistrictDressing` — component on the builder plus a data asset of soft model and surface paths. Replaces the builder's boxes with imported meshes and tiled Megascans surfaces; a missing asset keeps the box. Replaced boxes are hidden but keep collision.
  - `ADSNightLook` — moon, sky light, height fog (cut off at `FogCutoffDistanceMeters` so it does not tint the sky), unbound post process with fixed exposure. Reads `UDSNightLookSettings` (data asset, optional) and the menu graphics level. Owns `UDSLampLightPool` (nearest-lamp spot lights). Place it at the origin.
  - Sky: the Graybox map has `DS_NightSkySphere`, the engine `SM_SkySphere` at scale 250 with `M_DS_NightSky` (unlit, Is Sky, one Custom node: zenith/horizon gradient, warm city glow, `T_Sky_Stars`, `T_Sky_Clouds_M`, moon disk). Its `MoonDirection` parameter is set by hand to match the `MoonRotation` yaw in `DA_NightLook`.
  - `DSLook` (`DSLookMaterials.h`) — loads the editor-made `M_DS_Neon`, `M_DS_WetAsphalt`, `M_DS_Concrete`, `M_DS_Water` (sea: procedural waves in a Custom node, world-space normal; a second Custom node adds emissive moon glints, crests, and a grazing sheen: `GlintStrength`, `CrestStrength`, `SheenStrength`, `MoonDirection` matched by hand to `M_DS_NightSky`; each wave fades out at about 60 wavelengths from the camera to avoid moiré; all six run toward the shore (+Y) within about 35°, since opposite directions made standing waves; `WaterRoughness` 0.65 on the map builder keeps the sea above the SSR roughness limit 0.6, because far-sea SSR blinked to black) from `/Game/DriftSignal/Materials`, with engine fallbacks.
  - `ADSHUD` — canvas radio panel (bottom center), radio dial (bottom right, `FDSHUDDial`: speed arc, band boxes, signal dots n/5), sonar map (bottom left, `FDSHUDSonar`: car-up round map from builder roads and buildings collected at BeginPlay, sweep, pings, rim arrows, nearest open signal label), ending, title, pause, credits roll after the ending (`DA_Credits`), and fades from black (title at start, scene after TUNE IN). The corners read `UDSHUDStyle` (`DA_HUD`, `StyleAsset` in the HUD config) and hide on title, pause, and ending. Filled shapes go through `FDSHUDCanvasBatch` (persistent triangle lists, no per-frame allocation). No widget assets for those screens. Radio panel size, colors, and outside-zone opacity are `Config` properties in `DefaultGame.ini` `[/Script/DriftSignal.DSHUD]`.
  - `ADSTitleStage` — live scene behind the title, placed in Graybox at the pier's east end (`DS_TitleStage`): camera component (slow drift, `DriftOffset`, `DriftYawDegrees`, `DriftSeconds`), `CarSpot` (the car waits there), `ColumnSpot` (a look-only `ADSSignalZone` with `bDisplayOnly`: no trigger, no audio, not counted, hidden outside the title), quiet procedural static. TUNE IN blends to the car's camera (`BlendToCarSeconds`). On the title only the first music stem plays (`TitleFirstStemShare` in `DA_Music`).
  - Menu text: `FDSHUDText` draws Slate fonts on the canvas in five styles (Logo, Heavy, Body, Light, Mono). Fonts come from `DisplayFont` / `BodyFont` / `MonoFont` plus a typeface per style in `[/Script/DriftSignal.DSHUD]` (`DefaultGame.ini`, the one place to change them): `DS_Display` (Exo 2) and `DS_Mono` (Share Tech Mono) in `Content/DriftSignal/UI/Fonts`; empty uses engine Roboto. The title and frequencies screen is drawn in `DSHUDTitle.cpp`; pause still uses the older `DrawMenuOverlay`.
  - Ending: when the last transmission locks the controller enters `EDSMenuMode::Ending` (driving off): message typed along with the last transmission's voice (its length from `GetEndingVoiceSeconds`), Enter, then the 5/5 screen (`DSHUDEnding.cpp`, held at least `EndingSummaryHoldSeconds`), Enter, then the credits (`DSHUDCredits.cpp`, text in `DA_Credits` / `UDSCreditsData`), which roll up and return to the title; Enter skips them. The scene behind blurs through depth of field on the HUD's `BlurVolume` (the HUD actor is unhidden for it) and darkens (`EndingDarken`). Every music stem plays under it.
  - `ADriftSignalPlayerController` — vehicle input plus runtime menu actions. Title does not pause. Pause calls `SetPause`. First run applies `FirstRunGraphicsLevel` (default 1, Medium). E (`ScanKey`) is mapped in the always-on context and scans the observed zone while driving.

## Build
- Compile with `D:\UE_5.8\Engine\Build\BatchFiles\Build.bat DriftSignalEditor Win64 Development "-Project=D:\DriftSignal\DriftSignal.uproject" -WaitMutex -NoHotReloadFromIDE`.
- `-NoHotReloadFromIDE` is required when any Unreal editor is open. Live Coding's mutex is on the shared `UnrealEditor.exe`. Do not kill the other editor. This flag is not `-LiveCoding`.
- Do not launch the DriftSignal editor or `UnrealEditor-Cmd` unless the owner asks. Another project may already be open, and RAM is tight.
- Do not edit `.uasset` or `.umap` as text. New `UPROPERTY` defaults do not override values already saved on an asset.
- Packaging, not part of a normal compile: `Tools/package_win64.bat`. It was written and not run. The Graybox map must exist first. See `Documentation/PACKAGING.md`.

## Unreal MCP (editor bridge)
- The DriftSignal editor runs Epic's `ModelContextProtocol` server with `AllToolsets` at `http://127.0.0.1:8000/mcp` (`.mcp.json`, server name `unreal-mcp`). Both plugins have `TargetAllowList: Editor` in the `.uproject`, so they are not in a packaged game. Auto start is the per-user editor preference `bAutoStartServer` (`Saved/Config/WindowsEditor/EditorPerProjectUserSettings.ini`, not in git).
- Scene and asset work (placing actors, data asset values, material instances, saving maps, viewport captures, PIE checks) goes through MCP, not editor click-steps for the owner, when the editor is connected. Check with `get_current_level` / `find_assets` that the connected editor is DriftSignal first.
- Before any C++ change: ask the owner to close the editor, then build with `Build.bat` (command above). Do not rely on Live Coding.
- Send one MCP call at a time and wait for its result. Split long jobs (many actors, many assets, long PIE runs) into small calls.
- Console during PIE: the editor status-bar Cmd box, found with SlateInspector `Snapshot` (its `tb` ref changes per session). If the main window is not listed, press `Tilde` in the PIE window and type into the focused textbox. Never `sleep` inside a ProgrammaticToolset script: it blocks the game thread.
- Measuring: `bThrottleCPUWhenNotForeground` off and PIE window 1920x1080 (`PlayIn` section) while measuring, then restore both. `startfpschart`/`stopfpschart` give GPU and game-thread ms; `stat unit` does not draw in captures.

## Console
- `ds.HUD` (default 1) shows the radio HUD. `ds.DriftDebug` (default 0) shows the drift readout. `ds.Telemetry` (default 1) writes `Saved/Telemetry/drift_<timestamp>.csv`.
- Development only, registered with `FAutoConsoleCommandWithWorldAndArgs` because `UFUNCTION(Exec)` cannot sit inside `#if`: `ds.Goto N` (1-based), `ds.ResetSignals`, `ds.UnlockAll` (skips the last transmission, no fragments), `ds.Lock` (locks the zone the car is in as a real lock: fragment, music layer, save), `ds.Respawn`, `ds.Play` (closes the title or pause menu), `ds.Enter` (presses Enter in the open menu or ending), `ds.Drive T S H Sec [...]` (timed throttle/steer/handbrake steps through `UDSScriptedInputComponent`; a steer of S/M/D holds that band with -1/0/+1 steering; `ds.Drive stop`). Shipping does not register them.

## Tested vs not tested
- Compiled and previously run, before the graybox: `DriftSignal.Clarity.Clamps`, `CorrectBand`, `SpinPenalty`, `WrongBand`. Do not launch `UnrealEditor-Cmd` to rerun them unless asked.
- Compiled on 2026-11-18 and not run: `DriftSignal.Signals.LastTransmissionOpen`, `DriftSignal.Signals.Count`, `DriftSignal.Signals.Ending`.
- Seen in PIE through MCP on 2026-11-20 and 2026-11-21, Low and Medium quality: night sky sphere, gunmetal car paint, first-run Medium, night look, street lamps, neon, graybox district with Fab dressing, beacons and rings (locked and unlocked), title screen, `ds.Goto`, `ds.ResetSignals`, the antenna, the scan prompt, E starting a scan, the revealed boundary and band. Not seen from the coding sessions: procedural radio audio, frequency counter, ending, pause, the graphics menu, High quality, driving. The owner checklist is `Documentation/TEST_PLAN_M3.md`.
- Checked in PIE through MCP on 2026-11-25 with `au.DumpActiveSounds`: four stems run together; locks 1–3 brought in other, bass, drums at 0.8; ducking 0.4 inside an open zone and 0.24 under a fragment; the Concrete Echo fragment played through `FragmentAudio`; `ds.ResetSignals` faded all stems to 0. Nobody on the coding side has heard the audio. Not checked: four locks, the stem loop point at 120 s, the last transmission voice and ending together.
- Audio source files are in `RawAudio/` (LFS). Import copies in `Content/DriftSignal/Audio/` are git-ignored; the editor imports new files there only after its "Import" notification is accepted.
- Checked in PIE through MCP on 2026-11-25: dropping the car over the sea and turning it upside down both respawned it on the pier road (log `Respawn (…)`); `ds.Respawn` too. The sea showed as a dark band with moon glints from the hill. Not checked: pressing R or Backspace, a real drive off the pier, a car stuck on its side, the sea close up while moving.
- The Graybox map's builder `Boxes` are saved in the map and differ from the C++ default layout (it has `Sea`, `Outer apron`, `Edge …`). Change layout in the map through MCP; the C++ defaults only seed a new builder. The `Outer apron` (Skyline part, top about −0.35 m) must stay north of the pier edge (y ≥ −207.5 m), or it covers the sea (−1.5 m). On the map instance `SkylineMinDirectionY` is 0.15, so skyline cards stay on the land side.
- Seen in PIE through MCP on 2026-11-25: the radio dial and the sonar inside a zone (required band framed), after `ds.Lock` (1/5, label moved to the next signal), hidden on the title screen (`Saved/MCPShots/corners/`). Not seen: the matched-band pulse during a real drift, the dimmer arc track (`DialTrackAlpha`, built after the screenshots), the ending, other resolutions.
- Seen in PIE through MCP on 2026-11-30: skid marks along a scripted drift on the First Contact pad, two dark curved lines in the headlights (`Saved/MCPShots/skid/07_*`). Not seen: marks on roads and the hill, the ring buffer wrapping at 500 strips. Tire smoke seen the same day only with puffs held for 30 s and the car stopped in front of them (`Saved/MCPShots/smoke/12_frozen.png`); in a fast drift the chase camera passes the puffs, so how much smoke shows in normal play is not checked.
- `DA_Tuning_Default` may still store Handbrake Drift Min Speed 30 (C++ default 25). `DA_Signal_Test` may still store Lock Seconds 3 and decay 0.5. The graybox signals are transient data, not that asset.

## Unreal API honesty
- **Do not invent Unreal Engine functions, properties or headers.** Before using an engine API, find it in the installed engine source/headers (e.g. `Engine/Plugins/Experimental/ChaosVehiclesPlugin/` or `Engine/Source/`) and match the exact engine version installed.
- If unsure an API exists in this engine version, say so and propose a way to check — don't guess.

## Workflow (every change)
1. Inspect existing files and read relevant docs.
2. Explain the proposed change in a few lines.
3. Implement ONE small, focused feature.
4. Build (or ask the owner to build in the editor) and report the real result.
5. Update `Documentation/CHANGELOG.md` and `Documentation/DEVELOPMENT_LOG.md`.
6. Commit with a clear message.

- **Never claim something compiled, ran or was tested unless it actually did.** If you could not run it, say "not built/tested".
- Keep the project buildable at every commit. Don't overwrite working code without a reason.
- No huge code dumps: max ~2–3 new classes per step.
- Binary assets (.uasset/.umap) cannot be edited as text — give the owner clear editor steps instead.

## Source control
- Git + Git LFS. LFS tracks: `*.uasset *.umap *.fbx *.glb *.png *.jpg *.tga *.exr *.wav *.mp3 *.ogg *.blend`.
- Never commit: `Binaries/ Intermediate/ Saved/ DerivedDataCache/ .vs/ *.sln` (regenerated), packaged builds.
- Third-party Fab packs stay local and are git-ignored (`Content/Fab/`, `Content/Factory_Pack_V1/`, `Content/JVAD3D_SimpleWaterPuddles/`, `Content/Wooden_Pallet/`, `Content/Sayantan/`, `Content/Spec3d_IndustrialHall/`). A new pack folder gets an ignore line before any commit. Code must keep working without them.

## Assets & licensing
- Every external asset goes in `Documentation/ASSET_REGISTRY.md`: name, source URL, author, license, format, prep status, import status.
- Real car brands: logos/badges removed before any public build.
- The gift build's final transmission is a personal message; the public build uses a neutral ending. Keep it swappable via data asset.
