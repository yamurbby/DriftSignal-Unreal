# DRIFT//SIGNAL — Technical Architecture

Status: M3 graybox in code. The district level is not saved yet. Written from the source on disk. Playthrough items in `TEST_PLAN_M3.md` are still unchecked.

Engine association: `5.8` (`DriftSignal.uproject`). Installed engine: **5.8.4** at `D:\UE_5.8`.

## Module

One runtime module, `DriftSignal`. Editor and game targets use `BuildSettingsVersion.V7` and `EngineIncludeOrderVersion.Unreal5_8`.

`DriftSignal.Build.cs` public modules: Core, CoreUObject, Engine, InputCore, EnhancedInput, ChaosVehicles, PhysicsCore, UMG, Slate.

Enabled plugins: `ChaosVehiclesPlugin`, `ModelingToolsEditorMode` (editor only), `GameInputWindows` (Win64). Enhanced Input is a module dependency. The `.uproject` does not list a separate Enhanced Input plugin entry.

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

## Signal Lock

`FDSClarityMath::Step` is the clarity step: any drift adds, the required band is full rate, other bands use `WrongBandRate`, no decay while drifting, a new spin subtracts `SpinPenalty` once.

`ADSSignalZone` ticks after physics. It finds an `ADSVehiclePawn` overlapping the sphere. No data, no world, or a menu/pause (`AllowsTransmission`) silences audio and skips clarity. Overlaps report only the nearest zone. `Lock` ignores a second call. `SetLockedState` updates the beacon without saving; unlocking also silences.

`UDSProceduralRadio` runs when the zone has no StaticSound and no ClearSound. Samples are built on the game thread and copied in through `QueueAudio`. `ResetAudio` only flags the audio thread.

`UDSSignalSubsystem` loads slot `DriftSignalSignals` once in `Initialize`. Zones register in `BeginPlay` and apply that set. `FDSSignalRules` decides whether a last transmission may gain clarity, the registered/locked counts, and the ending states Idle, Showing, and Dismissed. `NotifyLocked` ignores an id that is already saved, so the ending arms once.

`ADSGrayboxBuilder` builds the district from meter arrays (Unreal centimetres are ×100) and, at `BeginPlay`, spawns five transient zones in the builder's transform. `EndPlay` destroys them. Layout and the empty-level click path are in `M3_GRAYBOX.md`.

## HUD and menus

`ADSHUD` draws the radio panel, `FREQUENCIES n/n`, `SIGNAL TOO WEAK`, and the last-transmission fade. While `ADriftSignalPlayerController` is not in `EDSMenuMode::Playing`, the HUD draws the title or pause instead and returns.

The controller creates boolean input actions and two mapping contexts at runtime. The pause context (Escape) stays mapped. The arrow and Enter context exists only while a menu is open. Vehicle contexts are removed rather than calling `DisableInput`, because both sets bind the same Enhanced Input component. Title does not call `SetPause`. Pause does, and `bShouldPerformFullTickWhenPaused` stays true. Opening a menu calls `SilenceZones` so audio stops even though a paused actor does not tick.

Graphics uses `UGameUserSettings::SetOverallScalabilityLevel` 0, 1, and 2. The first run writes Low when `DriftSignal.Menu` / `bGraphicsChosen` is missing from `GGameUserSettingsIni`.

## Dev commands and packaging

`ds.Goto`, `ds.ResetSignals`, `ds.UnlockAll`, and `ds.Respawn` are `FAutoConsoleCommandWithWorldAndArgs` objects compiled out of Shipping. They do not keep a `UWorld`.

`Tools/package_win64.bat` is a `RunUAT BuildCookRun` for Win64 Shipping of `/Game/DriftSignal/Maps/Graybox` into `D:\DriftSignal_Build`. It has not been run.

## Automation

| Test | State |
|---|---|
| `DriftSignal.Clarity.Clamps`, `CorrectBand`, `SpinPenalty`, `WrongBand` | Last run was 4/4 before the graybox. Not rerun since. |
| `DriftSignal.Signals.LastTransmissionOpen`, `Count`, `Ending` | Compiled 2026-11-18. Not run. |
