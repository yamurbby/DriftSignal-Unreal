# DRIFT//SIGNAL — Technical Architecture

Status: M0 foundation. Written 2026-11-17 from the Vehicle template project as it exists on disk. Not a design spec for features that are not in the repo yet.

Engine association: `5.8` (`DriftSignal.uproject`). Installed engine: **5.8.4** (changelist 58902052) at `D:\UE_5.8`.

## What exists now

One runtime module, `DriftSignal` (`Source/DriftSignal/`). Editor and game targets use `BuildSettingsVersion.V7` and `EngineIncludeOrderVersion.Unreal5_8`.

The template vehicle is **Chaos Vehicles**. The shared pawn is `ADriftSignalPawn` (`AWheeledVehiclePawn`). It owns front/back spring-arm cameras, binds Enhanced Input (steering, throttle, brake, handbrake, look, camera toggle, reset), and casts movement to `UChaosWheeledVehicleMovementComponent`. Concrete template subclasses:

- `ADriftSignalSportsCar` — sports car (abstract C++; the drivable actor is the Blueprint `BP_SportsCar_Pawn`).
- `ADriftSignalOffroadCar` — off-road car with chassis and tire meshes (abstract C++; Blueprint `BP_OffroadCar_Pawn`).

Wheels are `UChaosVehicleWheel` subclasses: `UDriftSignalWheelFront` / `UDriftSignalWheelRear`, plus sports and off-road specializations.

Other template C++ (time-trial and off-road variants, HUD widgets, game modes, player controllers) stays as generated. Default map and game mode are still the template:

- `EditorStartupMap` / `GameDefaultMap`: `/Game/VehicleTemplate/Maps/VehicleBasic`
- `GlobalDefaultGameMode`: `BP_VehicleAdvGameMode`

Enabled plugins in the `.uproject`: `ChaosVehiclesPlugin`, `ModelingToolsEditorMode` (editor only), `GameInputWindows` (Win64).

`DriftSignal.Build.cs` public modules: Core, CoreUObject, Engine, InputCore, EnhancedInput, ChaosVehicles, PhysicsCore, UMG, Slate.

There is no Signal Lock, drift assist, or project tuning data asset yet. Keyboard mapping is whatever the Vehicle template assets already contain (`Content/VehicleTemplate/Input/`).

## Planned classes (do not create until the milestone needs them)

Prefix `DS`. Tuning lives in data assets. Per-tick driving logic stays in small components on the vehicle pawn.

| Class | Role |
|---|---|
| `ADSVehiclePawn` | Subclass of `ADriftSignalSportsCar`. Owns tuning and, later, drift components. |
| `UDSVehicleTuning` | Data asset: assist strength, steering ramp, handbrake behavior, SHALLOW / MID / DEEP band ranges. |
| `UDSDriftComponent` | Each tick: slip angle, speed, is-drifting, current band. Broadcasts delegates. |
| `UDSDriftAssistComponent` | Counter-steer help and yaw damping from the tuning asset. Assist on by default. |
| `ADSSignalZone` | Volume actor: required band, lock duration, audio. Owns Clarity. |
| `UDSSignalSubsystem` | World subsystem: locked signals, music layers, "signals found" save. |

`ADSVehiclePawn` extends `ADriftSignalSportsCar`. `BP_SportsCar_Pawn` already parents that class (asset path `TP_VehicleAdvSportsCar`, redirected in `DefaultEngine.ini`). The sports-car constructor is what fills wheel setups, engine, transmission, steering, and chassis on the Chaos movement component. A parent of only `ADriftSignalPawn` would not run it.
