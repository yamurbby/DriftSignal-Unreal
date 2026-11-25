# DRIFT//SIGNAL — Technical Architecture

Status: M3 graybox in code. The district level is not saved yet. Written from the source on disk. Playthrough items in `TEST_PLAN_M3.md` are still unchecked.

Engine association: `5.8` (`DriftSignal.uproject`). Installed engine: **5.8.4** at `D:\UE_5.8`.

## Module

One runtime module, `DriftSignal`. Editor and game targets use `BuildSettingsVersion.V7` and `EngineIncludeOrderVersion.Unreal5_8`.

`DriftSignal.Build.cs` public modules: Core, CoreUObject, Engine, InputCore, EnhancedInput, ChaosVehicles, PhysicsCore, UMG, Slate.

Enabled plugins: `ChaosVehiclesPlugin`, `ModelingToolsEditorMode` (editor only), `GameInputWindows` (Win64), `ModelContextProtocol` and `AllToolsets` (editor only, the Unreal MCP bridge). Enhanced Input is a module dependency. The `.uproject` does not list a separate Enhanced Input plugin entry.

Default map and game mode are still the template until the Graybox level exists:

- `EditorStartupMap` / `GameDefaultMap`: `/Game/VehicleTemplate/Maps/VehicleBasic`
- `GlobalDefaultGameMode`: `BP_VehicleAdvGameMode`

`ADriftSignalGameMode` sets `HUDClass` to `ADSHUD`. The vehicle game-mode Blueprint parents that class. The player controller Blueprint parents `ADriftSignalPlayerController`.

## Vehicle

`ADriftSignalPawn` (`AWheeledVehiclePawn`) owns the cameras and the template Enhanced Input binds. `ADriftSignalSportsCar` fills the Chaos wheel, engine, and steering setup. `ADSVehiclePawn` subclasses the sports car and owns:

- `UDSVehicleTuning` — assist, steering ramp, handbrake, band ranges, sustain times. Saved asset values win over new C++ defaults.
- `UDSDriftComponent` — slip angle, speed, drifting, spinning, band. Debug tag in the component is the keyboard-sustain generation.
- `UDSDriftAssistComponent` — yaw damping and counter-steer while drifting.

The drivable Blueprint is the sports-car pawn wired to `DA_Tuning_Default`.

## Recovery

`UDSRecoveryComponent` ticks on `ADSVehiclePawn`. It counts seconds while up·worldUp < `FlipUpDot` and speed < `FlipMaxSpeedKmh`, and seconds while the actor is below `FallBelowZMeters`. Past `FlipSeconds` or `FallSeconds` it calls `RespawnNow`: the nearest point on any builder road center line (`FindNearestRoadPoint`), lifted `RespawnLiftMeters`, yaw along the road in the direction nearer the car's heading, velocities zeroed, Chaos inputs cleared, then a camera fade from black. If there is no road it uses a player start; if there is neither, it uprights the car in place. After a respawn, `RespawnGraceSeconds` pauses the checks. The template's `FlippedCheck` (a timer, dot < -0.2, in-place lift) is overridden empty, and `DoResetVehicle` (Backspace) plus the controller's R action call `RespawnNow`.

The sea in the Graybox map: the ground ends at the pier edge (y -207.5 m), a `Quay wall` (Curb) drops 3.5 m, and the `Sea` box (Water part, no collision) sits at -1.5 m and runs 2 km out. `M_DS_Water` has `bTangentSpaceNormal` off. One Custom node sums six sine waves in world XY: its inputs are WorldPosition, Time, `WaveStrength`, `WaveSpeed`, and CameraPositionWS, and distant waves fade to 30%. `BaseColor` and `Roughness` are parameters; the builder sets them from `WaterColor` and `WaterRoughness`.

## Signal Lock

`FDSClarityMath::Step` is the clarity step: any drift adds, the required band is full rate, other bands use `WrongBandRate`, no decay while drifting, a new spin subtracts `SpinPenalty` once.

`ADSSignalZone` ticks after physics. It finds an `ADSVehiclePawn` overlapping the sphere. No data, no world, or a menu/pause (`AllowsTransmission`) silences audio and skips clarity. Overlaps report only the nearest zone. `Lock` ignores a second call. `SetLockedState` updates the beacon without saving; unlocking also silences.

Since 2026-11-22 the zone has no beam and no floating rings. Afar: a thin pole (`AntennaPole`) just inside the rim with a cube lamp (`AntennaLamp`, emissive `M_DS_Neon` MID) and a small shadowless point light that blink in signal orange; locked, both are steady blue. Inside, the HUD shows `ScanPrompt` instead of the band and waveform until `BeginScan` (controller `ScanSignal`, key E in the always-on context, only in `Playing`, on `UDSSignalSubsystem::GetObservedZone`). The reveal runs `RevealSeconds`: boundary segments (precomputed transforms) are added in order over the first 70%, the boundary glow follows a smoothstep, and `ZoneLightCount` point lights fade in one after another, culled beyond `ZoneLightCullMeters`. `FDSClarityMath` only runs once `bScanned`. `SetLockedState(true)` and a saved lock show the full boundary at once; `SetLockedState(false)` (reset) clears the scan. All values are in `UDSSignalScanSettings`; the builder passes its `ScanSettings` (`DA_SignalScan`) to each spawned zone. Builder signal name labels are hidden in game.

`UDSProceduralRadio` runs when the zone has no StaticSound and no ClearSound. Samples are built on the game thread and copied in through `QueueAudio`. `ResetAudio` only flags the audio thread.

`UDSSignalSubsystem` loads slot `DriftSignalSignals` once in `Initialize`. Zones register in `BeginPlay` and apply that set. `FDSSignalRules` decides whether a last transmission may gain clarity, the registered/locked counts, and the ending states Idle, Showing, and Dismissed. `NotifyLocked` ignores an id that is already saved, so the ending arms once.

Lock fragment: `UDSSignalData::LockFragment` plays once through the zone's `FragmentAudio` (not spatialized) inside `Lock`, so a lock loaded from the save or set by `SetLockedState` stays quiet. Volume and a radio band (high-pass `FragmentHighPassHz`, low-pass `FragmentLowPassHz`) come from `UDSSignalScanSettings`. The procedural static is unaffected. The builder's `FDSGrayboxSignal::LockFragment` (soft) is loaded into the transient data at spawn.

## Music

`ADSMusicDirector` (placed in Graybox as `DS_MusicDirector`, `Settings` = `DA_Music`) creates one non-spatial `UAudioComponent` per `FDSMusicLayer` at `BeginPlay` and starts them all in one frame at volume 0. Each tick a layer's gain moves toward 1 when `UDSSignalSubsystem::GetLockedCount() >= LocksNeeded`, else 0, over `LayerFadeSeconds`. A duck level moves to `FragmentShare` while any zone plays its fragment (`IsAnyFragmentPlaying`), to `InZoneShare` inside an unlocked observed zone, else 1. Volume = `MasterVolume * Volume * gain * duck`. The stems never stop, so they stay in step; that needs looping assets with Virtualization Mode Play When Silent (the default Restart would restart a silent stem from 0). If every stem has stopped (non-looping assets), all restart together; one stopping alone logs a warning once.

`ADSGrayboxBuilder` builds the district from meter arrays (Unreal centimetres are ×100) and, at `BeginPlay`, spawns five transient zones in the builder's transform. `EndPlay` destroys them. Layout and the empty-level click path are in `M3_GRAYBOX.md`.

## Night look

`ADSNightLook` (one per level, at the origin) owns a movable moon (`UDirectionalLightComponent`), a sky light on the engine `GrayTextureCube` tinted purple, an `UExponentialHeightFogComponent` with a second thin high layer, an unbound `UPostProcessComponent`, and `UDSLampLightPool`. There is no sky atmosphere. The sky is a separate mesh in the map: `DS_NightSkySphere` (engine `SM_SkySphere`, scale 250, about 10 km radius, no collision, no shadow) with `/Game/DriftSignal/Materials/M_DS_NightSky`, an unlit Is Sky material built from one Custom node (zenith and horizon colors, warm city glow near the horizon, `T_Sky_Stars`, slowly panning `T_Sky_Clouds_M`, a moon disk and halo at `MoonDirection`). The fog stops at `FogCutoffDistanceMeters` (5000 m), so it covers distant buildings but not the sphere. `MoonDirection` is not driven by code; keep its yaw matched to `MoonRotation`. Post process: manual exposure with the physical camera off (EV100 0 plus `ExposureCompensation`), bloom, tint, saturation, contrast, vignette, dynamic GI None, reflections Screen Space or None.

Values come from `UDSNightLookSettings` (a `UPrimaryDataAsset`; with none assigned, its class defaults). `FDSNightQuality` Low / Medium / High sets lamp light count (4 / 8 / 12), moon shadows and distance, cascades, SSR, and volumetric fog (High only). The actor polls `UGameUserSettings::GetOverallScalabilityLevel` every 0.5 s, also while paused, and reapplies on a change. At BeginPlay it hides every other directional light, sky light, height fog, and sky atmosphere component in the level.

`UDSLampLightPool` keeps that many shadowless spot lights. Every 0.1 s it picks the lamps nearest the player camera. A light whose lamp is no longer wanted fades out over `LampFadeSeconds`, then moves to a wanted lamp and fades in (smoothstep), so nothing pops. Lights near the first lamp left out are also dimmed over `LampFadeMeters`. Lamp positions come from `ADSGrayboxBuilder::AppendLampLightWorldPoints`, computed from the layout arrays rather than cached, so builder BeginPlay order does not matter.

`ADSGrayboxBuilder` places lamp poles and heads along every road every `LampSpacingMeters` (one side when `bAlternateLampSides` is false), plus along every pad edge every `PadLampSpacingMeters` (0 = off; raised pads on the rail), and skips a lamp that would land on a pad, another road at the same height, a building, curb, or yard. Railed roads put the pole on the rail. Building boxes get four roofline neon strips; yards get a ground neon outline. Neon and lamp heads have no collision and cast no shadow.

`DSLook` loads `/Game/DriftSignal/Materials/M_DS_Neon` (emissive, `Color`), `M_DS_WetAsphalt` and `M_DS_Concrete` (`BaseColor`) only when the package exists. Missing assets fall back to engine materials. The zone rings and beacon use `M_DS_Neon`, which carries the instanced-static-mesh usage flag; without it they keep `EmissiveMeshMaterial` and its usage warning. Builder neon without `M_DS_Neon` uses flat `BasicShapeMaterial` so it adds no warning. `DefaultGame.ini` always cooks `/Game/DriftSignal/Materials`.

`DefaultEngine.ini`: `r.DynamicGlobalIlluminationMethod=0`, `r.ReflectionMethod=2`, `r.RayTracing=False`, `r.Shadow.Virtual.Enable=0`, `r.GenerateMeshDistanceFields=False`.

## District dressing

`ADSGrayboxBuilder` records every box it places per part (`GetPartBoxes`). After the boxes are built, `UDSDistrictDresser` (a component on the builder) reads them, the pads, roads, signals, and lamp spots, and adds one transient instanced mesh per imported asset. Which asset does which job is `UDSDistrictDressing`, a `UPrimaryDataAsset` of soft object paths with defaults pointing at the Fab imports. A path whose package is missing is skipped, so a clean clone without the packs still shows the graybox.

- Roads, pads, and the ground get flat tiles about 10 / 10 / 25 m wide carrying the Megascans surface with its `Tiling` and `Max Roughness` scalars set. The boxes stay visible under them for their sides and collision.
- Building boxes become `SM_full_hall` tiles stretched to fit; facade boxes are skipped while the hall mesh loads. Container slots get a container mesh fitted to the slot. Rails become guardrail pieces along their long axis, the pier barrier becomes concrete barriers with a bollard every sixth slot, pillars take the rock material, and lamp poles become the street light mesh (`Street_Light_A_05`) scaled to the lamp height, with `StreetLightBulbMaterial` (`MI_DS_LampBulb`, emissive) on slot `StreetLightBulbSlot` so every head glows without a dynamic light.
- Ground pads of at least 60 m get barrel and pallet clusters in two corners and five puddle decals, all kept out of the signal rings.
- A replaced part's instanced mesh is hidden with `SetVisibility(false)` and still blocks. Props without trusted collision get hidden cubes in `PropCollision`.

`Config/DefaultDeviceProfiles.ini` caps `TEXTUREGROUP_World`, `WorldNormalMap`, and `WorldSpecular` at 2048 for the Windows profile.

## HUD and menus

`ADSHUD` draws the radio panel, `SIGNAL TOO WEAK`, and the last-transmission fade, plus two corners from `UDSHUDStyle` (`DA_HUD`). Every pixel value is written for 1080 px and multiplied by ClipY / ReferenceHeight. The corners are skipped while the ending is up.

- `FDSHUDDial` (bottom right). A 48-segment half arc of thick lines. Track: SecondaryColor × `DialTrackAlpha`. Fill: PrimaryColor up to speed / `DialMaxKmh`. Notches every `DialTickStepKmh`. Speed in the engine large font with "KM/H" under it. Three band boxes: the current band is filled, the required band (scanned zone only) has a bright frame, and current = required fills with PrimaryColor and pulses at `MatchPulseHz`. One dot per registered signal, filled when locked, followed by `n/total`.
- `FDSHUDSonar` (bottom left). `Build` runs in `ADSHUD::BeginPlay` and copies the builder's road center lines and Building footprints into world meters. Each frame maps world points into the car frame (forward up), clips roads and building edges to the circle analytically, and fills only the buildings that lie fully inside. A 12-slice sweep wedge is faded with vertex alpha. Open signals get a dot and a ping ring (phase spread by index), locked ones a LockedColor dot, a too-weak last transmission is faded, and anything out of range becomes a rim arrow. The label shows the nearest open, not-too-weak signal with its distance rounded to 10 m; the string is rebuilt only when the signal or the rounded distance changes.
- `FDSHUDCanvasBatch` keeps one `FCanvasTriangleItem` whose `TriangleList` is `Reset` each frame (capacity kept) and drawn with one `DrawItem`, with per-vertex colors. Each corner draws one or two triangle batches, then canvas lines, then text. While `ADriftSignalPlayerController` is not in `EDSMenuMode::Playing`, the HUD draws the title or pause instead and returns.

The controller creates boolean input actions and two mapping contexts at runtime. The pause context (Escape) stays mapped. The arrow and Enter context exists only while a menu is open. Vehicle contexts are removed rather than calling `DisableInput`, because both sets bind the same Enhanced Input component. Title does not call `SetPause`. Pause does, and `bShouldPerformFullTickWhenPaused` stays true. Opening a menu calls `SilenceZones` so audio stops even though a paused actor does not tick.

Graphics uses `UGameUserSettings::SetOverallScalabilityLevel` 0, 1, and 2. The first run writes `FirstRunGraphicsLevel` (default 1, Medium; `EditDefaultsOnly` on the controller) when `DriftSignal.Menu` / `bGraphicsChosen` is missing from `GGameUserSettingsIni`.

## Dev commands and packaging

`ds.Goto`, `ds.ResetSignals`, `ds.UnlockAll`, `ds.Lock` (locks the observed zone through `Lock`: fragment, music, save), `ds.Drive`, `ds.Play`, and `ds.Respawn` are `FAutoConsoleCommandWithWorldAndArgs` objects compiled out of Shipping. They do not keep a `UWorld`.

`Tools/package_win64.bat` is a `RunUAT BuildCookRun` for Win64 Shipping of `/Game/DriftSignal/Maps/Graybox` into `D:\DriftSignal_Build`. It has not been run.

## Automation

| Test | State |
|---|---|
| `DriftSignal.Clarity.Clamps`, `CorrectBand`, `SpinPenalty`, `WrongBand` | Last run was 4/4 before the graybox. Not rerun since. |
| `DriftSignal.Signals.LastTransmissionOpen`, `Count`, `Ending` | Compiled 2026-11-18. Not run. |
