# Development log

## 2026-11-17 — M0 inspect and source control

### Environment (verified on this machine)

- Unreal: `.uproject` `EngineAssociation` is `5.8`. Launcher install is **5.8.4** (changelist 58902052, branch `++UE5+Release-5.8`) at `D:\UE_5.8`. `Engine/Build/Build.version` matches the launcher manifest.
- Visual Studio Community **2026** 18.12.0 (18.12.12405.243) at `C:\Program Files\Microsoft Visual Studio\18\Community`. Workload present: Game development with C++ (`NativeGame`) and Desktop development with C++.
- MSVC: **19.52.37029** (toolset folder `14.52.37025`). That version sits in UE 5.8's preferred range `14.50.35717–14.50.99999` and outside the banned `14.50.0–14.50.35722` range (`Engine/Config/Windows/Windows_SDK.json`).
- Windows SDK installed: **10.0.26100.0**. The engine's preferred SDK is 10.0.22621.0, which is not installed. 26100 is inside the allowed window (min 10.0.19041.0, max 10.9.99999.0), and UBT uses the highest allowed SDK when the preferred one is missing. Not treated as a blocker.
- Git **2.56.0.windows.2**. Git LFS **3.8.0**.

### Project

Vehicle template, module `DriftSignal`. Shared pawn `ADriftSignalPawn : AWheeledVehiclePawn`. Drivable Blueprints: `BP_SportsCar_Pawn`, `BP_OffroadCar_Pawn`. Startup map: `VehicleBasic`.

### Source control

`.gitignore` already excludes `Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/`, `.vs/`, `*.sln`, `*.slnx`, and packaged output. `.gitattributes` sends `uasset`, `umap`, `fbx`, `glb`, `png`, `jpg`, `tga`, `exr`, `wav`, `mp3`, `ogg`, and `blend` through LFS, which is the list in `CLAUDE.md`. Left both files unchanged.

### Owner check (2026-11-17)

Yağmur opened the project in the editor. It compiled with no errors. The template sports car drives in `VehicleBasic`. M0 accepted. That play session was not run from this coding session.

### Not done

- No drift detection or assist yet.

## 2026-11-17 — M1 vehicle pawn and tuning asset

### Choice

`ADSVehiclePawn` subclasses `ADriftSignalPawn`, not `AWheeledVehiclePawn` and not `ADriftSignalSportsCar`. The template pawn already owns cameras, Enhanced Input, and the Chaos movement component. The sports-car class only adds mesh and wheel defaults that belong on the Blueprint, which is copied from `BP_SportsCar_Pawn`.

### What the code does

`UDSVehicleTuning` is a `UPrimaryDataAsset`. Placeholder defaults:

| Field | Default | Live this step |
|---|---|---|
| SteeringRampUpSpeed | 2.0 input units/sec | Yes. Written to `SteeringInputRate.RiseRate` |
| SteeringRampDownSpeed | 3.5 | Yes. Written to `SteeringInputRate.FallRate` |
| HandbrakeRampUpSpeed / DownSpeed | 8.0 / 8.0 | Yes, `HandbrakeInputRate` |
| HandbrakeStrength | 1.0 | Yes. Scales `MaxHandBrakeTorque` on wheels with `bAffectedByHandbrake` |
| DriftAssistStrength | 0.35 | No. Waiting on the assist component |
| Shallow / Mid / Deep | 8–22 / 22–40 / 40–65 degrees | No. Waiting on drift detection |

Chaos already ramps steering. Its constructor default rate is 5 (`FVehicleInputRateConfig`). The asset replaces that rate every tick, so there is one ramp, and editing the asset does not need a recompile. An empty Tuning reference leaves the movement component's own rates and logs a warning.

### Engine headers checked (5.8.4 at D:\UE_5.8)

- `Engine/Source/Runtime/Engine/Classes/Engine/DataAsset.h` — `UPrimaryDataAsset`
- `Engine/Source/Runtime/Engine/Classes/GameFramework/Actor.h` — `BeginPlay`, `Tick(float DeltaSeconds)`
- `Engine/Plugins/Experimental/ChaosVehiclesPlugin/Source/ChaosVehicles/Public/ChaosVehicleMovementComponent.h` — `SetSteeringInput`, `SetHandbrakeInput`, `FVehicleInputRateConfig::RiseRate` / `FallRate`, `SteeringInputRate`, `HandbrakeInputRate`
- `Engine/Plugins/Experimental/ChaosVehiclesPlugin/Source/ChaosVehicles/Public/ChaosWheeledVehicleMovementComponent.h` — `Wheels`, `SetWheelHandbrakeTorque`
- `Engine/Plugins/Experimental/ChaosVehiclesPlugin/Source/ChaosVehicles/Public/ChaosVehicleWheel.h` — `MaxHandBrakeTorque`, `bAffectedByHandbrake` (public after `GENERATED_UCLASS_BODY`)
- `Engine/Source/Runtime/CoreUObject/Public/UObject/ObjectPtr.h` — `TObjectPtr::Get`
- `Engine/Source/Runtime/Core/Public/Math/UnrealMathUtility.h` — `FMath::Clamp`, `FMath::IsNearlyEqual`

`CalcHandbrakeInput` is not virtual and returns 0 or 1, so handbrake strength goes through `SetWheelHandbrakeTorque` instead of a float handbrake input.

### Build

`Build.bat DriftSignalEditor Win64 Development` finished with `Result: Succeeded` (66 seconds). UBT warned that MSVC 14.52.37029 is newer than its preferred 14.50.35717 and used the Windows 10.0.26100.0 SDK. Not played.

### Owner check

Yağmur created `BP_DS_SportsCar` (reparented onto `ADSVehiclePawn`), assigned `DA_Tuning_Default`, and set it as the default pawn. The car drives in the editor. Changing Steering Ramp Up Speed on the data asset changes steering without a recompile. That play session was not run from this coding session.

## 2026-11-17 — Parent class check

`BP_SportsCar_Pawn.uasset` stores native parent `/Script/TP_VehicleAdv.TP_VehicleAdvSportsCar`. `Config/DefaultEngine.ini` redirects that to `DriftSignalSportsCar`. Live parent is `ADriftSignalSportsCar`.

`ADriftSignalSportsCar::ADriftSignalSportsCar` writes the Chaos movement component:

- Chassis: `ChassisHeight` 144, `DragCoefficient` 0.31
- Wheels: `bLegacyWheelFrictionPosition` true, four setups. FL/FR `UDriftSignalSportsWheelFront` on `Phys_Wheel_FL` / `Phys_Wheel_FR`. BL/BR `UDriftSignalSportsWheelRear` on `Phys_Wheel_BL` / `Phys_Wheel_BR`. Offsets zero.
- Engine: `MaxTorque` 750, `MaxRPM` 7000, `EngineIdleRPM` 900, `EngineBrakeEffect` 0.2, `EngineRevUpMOI` 5, `EngineRevDownRate` 600. Torque curve is not set here (comment points at the Blueprint).
- Transmission: automatic gears, auto reverse, `FinalRatio` 2.81, change up 6000 / down 2000 RPM, gear change 0.2 s, efficiency 0.9. Forward ratios 4.25, 2.52, 1.66, 1.22, 1.0. Reverse ratio 4.04.
- Steering: `ESteeringType::Ackermann`, `AngleRatio` 0.7. Steering curve is not set here.
- Differential is not set in this constructor.

Wheel classes assigned above have their own constructors (`UDriftSignalWheelFront` / `Rear`, then the sports overrides). Those still run as long as the wheel class pointers stay.

Safest small fix: `ADSVehiclePawn` now subclasses `ADriftSignalSportsCar`, so a reparented duplicate still runs this constructor. Moving these numbers into `UDSVehicleTuning` would not bring back the Blueprint torque and steering curves, and it is a larger change than this step needs. The earlier note that said not to subclass the sports car is superseded by this check.

Rebuild of `DriftSignalEditor` Win64 Development after the parent change: `Result: Succeeded` (19 seconds). Driving was confirmed afterward by the owner, recorded above.

## 2026-11-17 — Drift detection

`UDSDriftComponent` ticks in `TG_PostPhysics` on `ADSVehiclePawn`. Slip angle is `acos` of the ground-plane dot product of actor forward and velocity. The sign comes from the Z component of their cross product: positive means velocity is to the right of the nose. Angle is 0 when horizontal velocity is nearly zero.

`bIsDrifting` turns on at `DriftEnterSpeedKmh` (30) and `DriftEnterAngleDegrees` (12), and off below `DriftExitSpeedKmh` (22) or `DriftExitAngleDegrees` (8). While drifting, the band is SHALLOW 8–22, MID 22–40, or DEEP 40–65. A shared edge goes to the deeper band. The current band stays for `DriftBandHysteresisDegrees` (2) past its edge. Outside a band, or when not drifting, the band is None. `OnDriftStarted`, `OnDriftEnded`, and `OnDriftBandChanged` fire only on a change.

The readout uses `UEngine::AddOnScreenDebugMessage`. Console variable `ds.DriftDebug` (`TAutoConsoleVariable<int32>`, default 1).

Headers checked in `D:\UE_5.8`:

- `GameFramework/Actor.h` — `GetVelocity`, `GetActorForwardVector`
- `Components/ActorComponent.h` — `TickComponent`
- `Engine/EngineBaseTypes.h` — `TG_PostPhysics`, `FTickFunction::TickGroup`, `ELevelTick`, `FActorComponentTickFunction`
- `Engine/Engine.h` — `AddOnScreenDebugMessage`, `GEngine`
- `Delegates/DelegateCombinations.h` — `DECLARE_DYNAMIC_MULTICAST_DELEGATE`, `_OneParam`
- `HAL/IConsoleManager.h` — `TAutoConsoleVariable` constructor `(Name, Default, Help, Flags)`, `GetValueOnGameThread`, `ECVF_Default`
- `GenericPlatformMath.h` — `FMath::Acos`, `FMath::Sign`
- `Math/UnrealMathUtility.h` — `FMath::RadiansToDegrees`, `FMath::Clamp`, `FMath::Abs`
- `Math/Vector.h` — `IsNearlyZero`, `GetSafeNormal`, `DotProduct`, `CrossProduct`
- `Math/Color.h` — `FColor::Cyan`

`Build.bat DriftSignalEditor Win64 Development` after this component: `Result: Succeeded` (45 seconds). Not driven yet. Acceptance is a handbrake circle in `VehicleBasic` with angles that match the band on screen.

### Reverse and spin

Owner test: reverse gear and a nose pointing backward of the velocity read about ±180° and showed DRIFT.

`GetCurrentGear` and `GetTargetGear` are on `UChaosVehicleMovementComponent`. `SetTargetGear` in that header says -1 is reverse, 0 is neutral, 1+ is forward. Either gear below 0 blocks a drift. So does a negative ground-plane dot of actor forward and velocity. `DriftSpinAngleDegrees` defaults to 90. Above that, `bIsSpinning` is set, `bIsDrifting` is clear, and `CurrentBand` is None. The debug word is SPIN. A straight reverse is about 180°, so it shows SPIN rather than DRIFT.

The debug band label is OVER when the absolute angle is above `DeepBand.MaxAngleDegrees`. That label does not change `CurrentBand`.

A normal `Build.bat` link failed while the editor had Live Coding active. Re-running with `-LiveCoding` compiled the changed files but did not link the DLL, so the editor kept showing DRIFT in reverse. After the editor was closed, a normal full link succeeded (31 seconds) and linked `UnrealEditor-DriftSignal.dll`. The debug line is tagged `v3`. Owner confirmed that tag is on screen: reverse shows SPIN, and driving straight shows grip.

## 2026-11-17 — Drift assist v1

Keyboard steering is on or off, so the nose often keeps rotating after the slide has started. Assist does not steer for the player and does not push the car into a bigger angle. It only acts when `UDSDriftComponent::bIsDrifting` is true and the car is not spinning.

It ticks in `TG_PrePhysics`, using the drift state from the previous post-physics tick. Yaw rate is the mesh angular velocity (`GetPhysicsAngularVelocityInRadians`) dotted with the actor up vector. `FVehicleState::VehicleWorldAngularVelocity` is the same unit, but `VehicleState` is a protected member of `UChaosVehicleMovementComponent`, so assist does not read it. There is no public in-air query used here. Assist stays off unless the drift component already says the car is drifting, which requires speed and slip on the ground plane.

If absolute slip is above `DriftAssistTargetAngleDegrees`, two terms are added, then clamped:

- Yaw damping opposes the yaw rate. It fades in across `DriftAssistFullEffectDegrees` of extra slip, so the first part of a drift is not braked.
- Counter-steer acceleration is `sign(slip) * excess degrees * DriftAssistCounterSteer`. Positive slip means velocity is to the right of the nose, and positive yaw acceleration turns the nose right, toward that velocity.

Both terms are multiplied by `DriftAssistStrength`. The torque goes to the skeletal mesh with `AddTorqueInRadians(..., NAME_None, true)`, so the value is an angular acceleration and the chassis mass does not scale it. `UChaosVehicleSimulation::AddTorqueInRadians` is not used: that function is on the simulation object, and `VehicleSimulationPT` is protected.

Tuning knobs on `UDSVehicleTuning`, placeholder defaults:

| Knob | Default | Unit |
|---|---|---|
| DriftAssistStrength | 0.35 | 0–1 scale |
| DriftAssistTargetAngleDegrees | 32 | degrees of absolute slip before assist starts |
| DriftAssistFullEffectDegrees | 25 | extra degrees until damping is at full scale |
| DriftAssistYawDamping | 3 | rad/s² per rad/s of yaw, before strength, at full effect |
| DriftAssistCounterSteer | 0.05 | rad/s² per degree of excess slip, before strength |
| DriftAssistMaxYawAcceleration | 2.5 | rad/s² cap |

Debug line: `DS assist v1`, console variable `ds.DriftAssistDebug`. The drift readout tag is still `v3` because `UDSDriftComponent` was not changed.

Headers checked in `D:\UE_5.8`:

- `PrimitiveComponent.h` — `AddTorqueInRadians`, `GetPhysicsAngularVelocityInRadians`, `IsSimulatingPhysics`
- `ChaosVehicleMovementComponent.h` — `AddTorqueInRadians` is on `UChaosVehicleSimulation`; `VehicleState` is protected. Neither is called.
- `WheeledVehiclePawn.h` — `GetMesh`
- `Actor.h` — `GetActorUpVector`
- `EngineBaseTypes.h` — `TG_PrePhysics`

First compile failed because `VehicleState` is protected (`error C2248`). After that read was removed, `Build.bat DriftSignalEditor Win64 Development` linked `UnrealEditor-DriftSignal.dll` and finished `Result: Succeeded` (6 seconds). Not driven. Acceptance is still the keyboard figure-8.

## 2026-11-17 — Drift telemetry

`ds.Telemetry` defaults to 1. While it is on, `UDSDriftComponent` opens `Saved/Telemetry/drift_YYYYMMDD_HHMMSS.csv` through `IFileManager::CreateFileWriter` and writes one row each 1/20 second. `EndPlay` calls `FArchive::Flush` and closes the file. Turning the variable off mid-session does the same flush.

Columns: `time,speed_kmh,slip_deg,state,band,steer_input,throttle_input,handbrake,assist_accel`. State is `grip`, `DRIFT`, or `SPIN`. Band matches the slip line, including `OVER` past the deep-band max. Steering, throttle, and handbrake come from `GetSteeringInput`, `GetThrottleInput`, and `GetHandbrakeInput` on `UChaosVehicleMovementComponent`. `assist_accel` is the yaw acceleration from `UDSDriftAssistComponent`.

The yellow per-frame assist line is removed. The summary line stays up for the whole session: drifts started, drifts that returned to grip, drifts that ended in SPIN, the longest drift in seconds (including the one in progress), and the maximum absolute slip. A reverse that shows SPIN without a drift does not increment the spin count.

Debug tag is `v4` on both the slip line and the summary. `ds.DriftDebug 0` hides only the slip line.

Headers checked for this step: `Misc/Paths.h` `ProjectSavedDir`, `HAL/FileManager.h` `CreateFileWriter` and `MakeDirectory`, `Serialization/Archive.h` `Flush`, `Misc/DateTime.h` `ToString` format `%Y%m%d_%H%M%S`, `ChaosVehicleMovementComponent.h` `GetSteeringInput`, `GetThrottleInput`, `GetHandbrakeInput`, `ActorComponent.h` `EndPlay`.

## 2026-11-17 — Handbrake initiation

Telemetry: at about 100 km/h, full steer plus handbrake kept slip near 3° and slowed the car in a straight line. Throttle plus steer made 13–27° drifts that recovered. Assist never fired because its target was 32°. Near 0 km/h, slip became ±180 and the state was SPIN.

`ChaosWheeledVehicleMovementComponent::SetWheelSlipGraphMultiplier` writes `LateralSlipGraphMultiplier`. In `ChaosVehiclesCore/Private/WheelSystem.cpp`, that multiplier is applied to lateral force only inside the branch where `LateralSlipGraph` is not empty. `UChaosVehicleWheel`'s constructor does not fill that curve, and the sports wheel constructors do not either. `SetWheelFrictionMultiplier` writes `FrictionMultiplier`, which `WheelSystem.cpp` uses as `AvailableGrip = ForceIntoSurface * SurfaceFriction * FrictionMultiplier`. The friction circle then scales both longitudinal and lateral force. That is the call that changes this car.

While `GetHandbrakeInput` is true and speed is above `HandbrakeDriftMinSpeedKmh` (30), each wheel with `EAxleType::Rear` is set to `FrictionForceMultiplier * HandbrakeRearGripMultiplier` (0.2). `SetWheelSlipGraphMultiplier` is passed the same scale so a wheel that does have a curve is reduced too. After release, the scale returns to 1 over `HandbrakeGripRecoverySeconds` (0.35) using `FMath::FInterpConstantTo`. `HandbrakeYawKick` (1.5 rad/s²) times `GetSteeringInput` is added as `AddTorqueInRadians` with `bAccelChange` true. Positive steer yaws right.

`DriftAssistTargetAngleDegrees` default is 18. Below `DriftLowSpeedGripKmh` (5), slip is forced to 0, spin and drift are cleared. Debug tag is `v5`. If `DA_Tuning_Default` still shows 32 for the assist target, that value was saved on the asset and the new C++ default will not replace it; set it to 18.

Normal full link succeeded: `Result: Succeeded`, 66 seconds, `Link [x64] UnrealEditor-DriftSignal.dll`. Not driven.

## 2026-11-17 — Drift sustain

Session 3 held the handbrake for the whole slide, and speed fell from about 65 km/h to 24 km/h in a second, so drifts lasted 0.3–1.1 s.

A handbrake press above `HandbrakeDriftMinSpeedKmh` opens `HandbrakeDriftWindowSeconds` (0.4). Rear grip and the yaw kick run only inside that window. `GetHandbrakeInput` is still read from `UChaosVehicleMovementComponent`. After the window, if `bIsDrifting` and the key is still down, each `bAffectedByHandbrake` wheel gets `SetWheelHandbrakeTorque` of 0. `ChaosWheeledVehicleMovementComponent.cpp` applies `HandbrakeInput * PWheel.HandbrakeTorque`, so a zero torque stops the lock without clearing the input. When the drift ends, torque is restored to `MaxHandBrakeTorque * HandbrakeStrength`, which is what still stops the car. The assist tick lists the pawn tick as a prerequisite, so this write happens after `ApplyTuning`.

`DriftSpeedRetention` (1.5) times throttle times `DriftAssistStrength` is clamped to 1. That fraction of the kilometres per hour lost since the retained ceiling is applied with `UPrimitiveComponent::AddForce` along `GetPhysicsLinearVelocity` (horizontal), `bAccelChange` true. The ceiling only moves up when the car is already faster, so the force cannot add speed.

Telemetry header adds `drift_id` (0 outside a drift). On drift end, `LogDriftSignal` prints id, duration, entry speed, exit speed, max slip, and `grip` or `SPIN`. Debug tag is `v6`.

Headers checked: `ChaosVehicleMovementComponent.h` `GetHandbrakeInput`, `GetThrottleInput`, `GetSteeringInput`; `ChaosWheeledVehicleMovementComponent.h` `SetWheelHandbrakeTorque`, `SetWheelFrictionMultiplier`, `SetWheelSlipGraphMultiplier`; `ChaosVehicleWheel.h` `MaxHandBrakeTorque`, `bAffectedByHandbrake`, `EAxleType`; `PrimitiveComponent.h` `AddForce`, `GetPhysicsLinearVelocity`, `AddTorqueInRadians`.

Normal full link succeeded: `Result: Succeeded`, 51 seconds, `Link [x64] UnrealEditor-DriftSignal.dll`. Not driven.

## 2026-11-17 — Drift angle controller

v6 kept speed, but the slide died when the 0.4 s handbrake window ended. Rear grip returned, and the old assist only pushed slip down toward 18°, so a held steer straightened the car in about half a second.

`SetSteeringInput` is documented as −1 to 1. Positive steering still yaws the nose right, and positive slip is still velocity to the right of the nose, which is a left-hand slide. Steering into that slide is the opposite sign (`steer * slip < 0`) and selects `DeepTargetDegrees` (50). The same sign is counter-steer and selects `ShallowTargetDegrees` (15). Below `SteerNeutralThreshold` (0.2) the target is `MidTargetDegrees` (30). `FInterpConstantTo` moves the absolute target at `TargetBlendSpeed` (90 deg/s), then the slide sign is applied.

The yaw command is `(DriftAngleProportional * (slip − target) + DriftAngleDerivative * slipRate) * DriftAssistStrength`, clamped by `DriftAssistMaxYawAcceleration`, and applied with `AddTorqueInRadians` (`bAccelChange` true). While sustaining, the target stays at 15–50, so the torque does not pull toward 0. Above `DriftSpinCorrectionDegrees` (80) the command is the full max yaw acceleration on the sign of the slip.

Rear grip uses `SetWheelFrictionMultiplier` and `SetWheelSlipGraphMultiplier` on `EAxleType::Rear`. The handbrake window still writes `HandbrakeRearGripMultiplier`. After that, a sustained drift writes `DriftRearGripMultiplier` (0.6). Sustain requires throttle above `DriftSustainThrottle` (0.5). It ends after `ThrottleReleaseExitSeconds` (0.3) below that throttle, or `CounterSteerExitSeconds` (0.6) of counter-steer, and grip then returns to 1 over `ExitRecoverySeconds` (0.4). Speed retention is unchanged: `AddForce` along `GetPhysicsLinearVelocity`. Handbrake torque is still zeroed with `SetWheelHandbrakeTorque` after the initiation window while the drift continues.

`DriftAssistTargetAngleDegrees`, the old yaw damping, and the old counter-steer gain are no longer read. CSV column `target_deg` is the signed smoothed target. Debug tag is `v7`.

Headers checked: `ChaosVehicleMovementComponent.h` `SetSteeringInput`, `GetSteeringInput`, `GetThrottleInput`, `GetHandbrakeInput`; `ChaosWheeledVehicleMovementComponent.h` `SetWheelFrictionMultiplier`, `SetWheelSlipGraphMultiplier`, `SetWheelHandbrakeTorque`; `ChaosVehicleWheel.h` `EAxleType`, `FrictionForceMultiplier`, `MaxHandBrakeTorque`, `bAffectedByHandbrake`; `PrimitiveComponent.h` `AddTorqueInRadians`, `AddForce`, `GetPhysicsLinearVelocity`.

Normal full link succeeded: `Result: Succeeded`, 43 seconds, `Link [x64] UnrealEditor-DriftSignal.dll`. Not driven.

## 2026-11-18 — Telemetry analyzer

`Tools/analyze_telemetry.py` reads a telemetry CSV with the stdlib `csv` module. Drifts are groups of `drift_id` when that column exists, otherwise contiguous `DRIFT` rows. The end state is the first row after the drift. `|slip|` samples below 5 km/h are skipped. Ran on all six files in `Saved/Telemetry`. Exit code 0.

Latest file, `drift_20261117_234629.csv`:

```
file: drift_20261117_234629.csv
rows: 1041
drifts: 7
  1  start 8.99s  duration 0.61s  entry 63 km/h  exit 28 km/h  max |slip| 24 deg  bands SHALLOW  end grip
  2  start 14.75s  duration 0.89s  entry 72 km/h  exit 18 km/h  max |slip| 58 deg  bands SHALLOW,MID,DEEP  end grip
  3  start 21.66s  duration 0.90s  entry 47 km/h  exit 48 km/h  max |slip| 23 deg  bands SHALLOW  end grip
  4  start 25.75s  duration 0.80s  entry 65 km/h  exit 23 km/h  max |slip| 40 deg  bands SHALLOW,MID  end grip
  5  start 30.25s  duration 1.54s  entry 76 km/h  exit 38 km/h  max |slip| 67 deg  bands SHALLOW,MID,DEEP  end SPIN
  6  start 36.63s  duration 5.45s  entry 82 km/h  exit 83 km/h  max |slip| 66 deg  bands SHALLOW,MID,DEEP  end grip
  7  start 48.13s  duration 1.21s  entry 71 km/h  exit 10 km/h  max |slip| 64 deg  bands SHALLOW,MID,DEEP  end SPIN
session: drifts 7  clean 5  spins 2  median 0.90s  max 5.45s
drift rows: handbrake on 100% of rows, mean throttle 0.87, throttle > 0.5 on 87% of rows
session rows: handbrake on 62% of rows, mean throttle 0.76, throttle > 0.5 on 76% of rows
|slip| samples below 5 km/h are ignored
```

## 2026-11-18 — Signal Lock core

Clarity is `FDSClarityMath::Step`. A spin with `bResetOnSpin` returns 0. A drift whose band matches the required band adds `DeltaTime / LockSeconds` (or jumps to 1 if lock time is 0). Any other drift subtracts `DecayPerSecond * 0.5 * DeltaTime`. Otherwise clarity subtracts `DecayPerSecond * DeltaTime`. The result is clamped to 0..1.

`ADSSignalZone` ticks in `TG_PostUpdateWork`, after the drift component. The sphere is query-only and overlaps Pawn, Vehicle, and PhysicsBody (`USphereComponent::SetCollisionResponseToChannel`, `SetGenerateOverlapEvents`). The player is the first overlapping `ADSVehiclePawn` from `GetOverlappingActors`. Two `UAudioComponent`s crossfade with `SetVolumeMultiplier`: static is `1 - clarity`, clear is `clarity`. At 1, `Stop` on the static and `Play` on the clear. `OnSignalLocked` is a BlueprintAssignable dynamic delegate.

`UDSSignalSubsystem::Initialize` loads slot `DriftSignalSignals` through `UGameplayStatics::LoadGameFromSlot`. A new lock uses `CreateSaveGameObject` and `SaveGameToSlot`. `OnAnySignalLocked` fires once per id. `OnAllSignalsLocked` fires when every registered zone that has an id is in that set.

Headers checked: `DataAsset.h` `UPrimaryDataAsset`; `SaveGame.h` `USaveGame`; `GameplayStatics.h` `CreateSaveGameObject`, `SaveGameToSlot`, `LoadGameFromSlot`; `WorldSubsystem.h` `Initialize`; `World.h` `GetSubsystem`; `SphereComponent.h` `SetSphereRadius`; `PrimitiveComponent.h` `GetOverlappingActors`, `SetGenerateOverlapEvents`; `AudioComponent.h` `SetSound`, `Play`, `Stop`, `IsPlaying`, `SetVolumeMultiplier`; `Engine.h` `AddOnScreenDebugMessage`; `EngineTypes.h` `ECC_Pawn`, `ECC_Vehicle`, `ECC_PhysicsBody`.

Normal full link succeeded: `Result: Succeeded`, 73 seconds, `Link [x64] UnrealEditor-DriftSignal.dll`. Not placed in a map.

## 2026-11-18 — Clarity automation tests

`DSClarityMathTests.cpp` registers four `IMPLEMENT_SIMPLE_AUTOMATION_TEST` cases under `DriftSignal.Clarity`, flags `EditorContext | ProductFilter`.

Headless command:

`UnrealEditor-Cmd.exe DriftSignal.uproject -nullrhi -unattended -nopause -nosplash -ExecCmds="Automation RunTests DriftSignal; Quit"`

Real output:

```
LogAutomationCommandLine: Display: Found 4 automation tests based on 'DriftSignal'
	DriftSignal.Clarity.Clamps
	DriftSignal.Clarity.CorrectBand
	DriftSignal.Clarity.SpinResets
	DriftSignal.Clarity.WrongBand
LogAutomationController: Display: Test Completed. Result={Success} Name={Clamps} Path={DriftSignal.Clarity.Clamps}
LogAutomationController: Display: Test Completed. Result={Success} Name={CorrectBand} Path={DriftSignal.Clarity.CorrectBand}
LogAutomationController: Display: Test Completed. Result={Success} Name={SpinResets} Path={DriftSignal.Clarity.SpinResets}
LogAutomationController: Display: Test Completed. Result={Success} Name={WrongBand} Path={DriftSignal.Clarity.WrongBand}
LogAutomationCommandLine: Display: **** TEST COMPLETE. EXIT CODE: 0 ****
```

The process exit code was 0. That run also logged `Failed to read file .../DriftSignalSignals.sav` because `LoadGameFromSlot` was called when the slot did not exist. `DoesSaveGameExist` now guards that load (`GameplayStatics.h`). A later link succeeded (`Result: Succeeded`, 24 seconds, `UnrealEditor-DriftSignal.dll`). The four tests were not re-run after that one-line guard.

## 2026-11-18 — Radio HUD

`BP_VehicleAdvGameMode.uasset` names its parent `/Script/DriftSignal.DriftSignalGameMode`. It serializes `PlayerControllerClass` and does not serialize `HUDClass`. `AGameModeBase`'s constructor sets `HUDClass` to `AHUD`, then `ADriftSignalGameMode` sets it to `ADSHUD`. `ADriftSignalPlayerController::BeginPlay` also calls `ClientSetHUD` (`PlayerController.h`, reliable client). No map or Blueprint edit.

The panel uses `AHUD::DrawRect`, `DrawLine`, `DrawText`, and `GetTextSize`. The font is `UEngine::GetSmallFont` (`Engine.h`). Canvas size comes from `UCanvas::SizeX` and `SizeY` (`Canvas.h`). Colors are a translucent night purple, electric blue for the lit band and the waveform, and orange for the required-band outline and `SIGNAL LOCKED`. That message lasts 2 seconds after the zone reports locked.

The current band is `UDSDriftComponent::CurrentBand`. Inside a zone, `UDSSignalSubsystem::GetObservedZone` returns the `ADSSignalZone`, and the HUD reads `GetClarity`, `IsLocked`, and `SignalData`. The waveform mixes `FMath::FRandRange` with `FMath::Sin`; clarity 0 is noise and clarity 1 is the sine.

`ds.HUD` defaults to 1. `ds.DriftDebug` now defaults to 0. While the HUD is on, the cyan line and the session summary draw only when `ds.DriftDebug` is 1. With the HUD off, those lines come back. Debug tag is `v9`.

The first link failed (`error C2027` undefined `UCanvas`). Including `Engine/Canvas.h` fixed it. Second link: `Result: Succeeded`, 6 seconds, `Link [x64] UnrealEditor-DriftSignal.dll`.

Headless rerun, process exit code 0:

```
LogAutomationCommandLine: Display: Found 4 automation tests based on 'DriftSignal.Clarity'
LogAutomationController: Display: Test Completed. Result={Success} Name={Clamps} Path={DriftSignal.Clarity.Clamps}
LogAutomationController: Display: Test Completed. Result={Success} Name={CorrectBand} Path={DriftSignal.Clarity.CorrectBand}
LogAutomationController: Display: Test Completed. Result={Success} Name={SpinResets} Path={DriftSignal.Clarity.SpinResets}
LogAutomationController: Display: Test Completed. Result={Success} Name={WrongBand} Path={DriftSignal.Clarity.WrongBand}
LogAutomationCommandLine: Display: **** TEST COMPLETE. EXIT CODE: 0 ****
```

The panel itself was not seen in the editor.

## 2026-11-18 — Keyboard drift sustain (v10)

Playtest `drift_20261118_124715.csv`: drifts died in about a second because throttle 0 ended sustain even with the handbrake held, a handbrake with steer 0 did not kick, and a handbrake pressed before the speed gate never opened. The HUD also hid the drift word.

`UpdateHandbrakeWindow` keeps the start pending for the whole handbrake hold. It opens once speed is at least `HandbrakeDriftMinSpeedKmh`. Non-zero steer sets the kick sign. Steer 0 samples `GetPhysicsAngularVelocityInRadians` dotted with the actor up vector once, and kicks when that yaw rate reaches `HandbrakeYawKickDeadzone`. `SetWheelHandbrakeTorque` stays 0 whenever the handbrake is held during a drift, including the initiation window. `PrimitiveComponent.h` in 5.8 declares `GetPhysicsAngularVelocityInRadians`.

Sustain stays while throttle is above `DriftSustainThrottle` or `GetHandbrakeInput()` is true. The release timer is the new `InputReleaseExitSeconds` (0.4). `ThrottleReleaseExitSeconds` remains on the asset and is not read. Over-rotation no longer latches the exit.

`ADSHUD` draws `DRIFT` plus the absolute slip, or `SPIN`, above the radio panel. A drift start fills a rect for `DriftFlashSeconds` (0.35). Telemetry rows append `GetActorLocation()` in meters as `pos_x,pos_y`. Tag is `v10`.

The first link attempt failed because the editor was open (`Unable to build while Live Coding is active`). After the editor was closed, the normal link succeeded: `Result: Succeeded`, 56.63 seconds, `[8/9] Link [x64] UnrealEditor-DriftSignal.dll`. The DLL timestamp was 11/18/2026 1:10:11 PM. Not driven after that link.

`DA_Tuning_Default` was not edited. A saved Handbrake Drift Min Speed of 30 still overrides the new C++ default of 25. `InputReleaseExitSeconds` and `HandbrakeYawKickDeadzone` are new, so they apply at 0.4 and 0.2 without a resave.

## 2026-11-18 — Forgiving signal lock (v11)

Playtest: drifts in the zone lasted 1–2 seconds, and with the handbrake held and the throttle released speed fell from 74 to 28 km/h in 1.8 seconds. Clarity never passed 34% because it decayed between drifts and needed 3 seconds of the required band.

`ApplySpeedRetention` now scales with `max(throttle, handbrake)` and still runs only while `bIsDrifting` is set and the car is not spinning. Handbrake is 1 when `GetHandbrakeInput()` is true.

`FDSClarityMath::Step` adds clarity for every drift. The required band uses `DeltaTime / LockSeconds`. Any other band multiplies that by `WrongBandRate`. There is no decay on a drifting step. Otherwise clarity subtracts `DecayPerSecond * DeltaTime`, except the step where `bSpinStarted` is set, which subtracts `SpinPenalty` once. `ADSSignalZone` sets that flag on the rising edge of `bIsSpinning`. Defaults on `UDSSignalData`: `LockSeconds` 2.0, `WrongBandRate` 0.4, `ClarityDecayPerSecond` 0.1, `SpinPenalty` 0.25. `bResetOnSpin` is still serialized and is not read.

Below `SpinReportMinSpeedKmh` (10) the drift component forces grip: `bIsSpinning` stays false and a drift cannot start or continue. That property is new, so a saved tuning asset picks up 10 without a resave. Tag is `v11`.

`DA_Signal_Test.uasset` was not edited. If its details panel still shows Lock Seconds 3 and Clarity Decay Per Second 0.5, those saved numbers still win. Wrong Band Rate and Spin Penalty are new and apply at 0.4 and 0.25 without a resave. Reset On Spin no longer zeros clarity.

Normal full link, editor closed, no `-LiveCoding`: `Result: Succeeded`, 51.70 seconds, `[11/12] Link [x64] UnrealEditor-DriftSignal.dll`.

Headless rerun, process exit code 0:

```
LogAutomationCommandLine: Display: Found 4 automation tests based on 'DriftSignal.Clarity'
LogAutomationController: Display: Test Completed. Result={Success} Name={Clamps} Path={DriftSignal.Clarity.Clamps}
LogAutomationController: Display: Test Completed. Result={Success} Name={CorrectBand} Path={DriftSignal.Clarity.CorrectBand}
LogAutomationController: Display: Test Completed. Result={Success} Name={SpinPenalty} Path={DriftSignal.Clarity.SpinPenalty}
LogAutomationController: Display: Test Completed. Result={Success} Name={WrongBand} Path={DriftSignal.Clarity.WrongBand}
LogAutomationCommandLine: Display: **** TEST COMPLETE. EXIT CODE: 0 ****
```

## 2026-11-18 — Test signal asset

`DA_Signal_Test.uasset` was created in the editor and left untracked, along with a new external actor under `Content/__ExternalActors__/VehicleTemplate/Maps/VehicleBasic/A/H7/` and a change to `D/ON/30UZRS345MWZ1YXXD70PUR.uasset`. Those are the M2 test signal and the zone placed in `VehicleBasic`. They are committed as LFS assets. No code, and the editor was not opened from here.

## 2026-11-18 — M3 graybox geometry

`ADSGrayboxBuilder` is one actor. `OnConstruction` and `BeginPlay` both call `RebuildGeometry`, which clears nine `UInstancedStaticMeshComponent`s and adds instances. The cube is `LoadObject` of `/Engine/BasicShapes/Cube.Cube` (that asset is in the 5.8 content tree). The material is `/Engine/BasicShapes/BasicShapeMaterial`, tinted with `UMaterialInstanceDynamic::SetVectorParameterValue` on `BaseColor`. That name is a vector parameter in the 5.8 asset. `AddInstance` is `UInstancedStaticMeshComponent::AddInstance(FTransform, bool bWorldSpace)`.

Layout numbers live on `Boxes`, `Roads`, and `Yards`, filled once in the constructor. Units in the arrays are meters. The actor origin is the parking center. Ground is 700 x 500. Water is a 700 x 40 strip centered at y = -230 with `ECollisionEnabled::NoCollision`. Parking is a 100 x 100 pad with curbs on the west, north, and south, and gaps for the hill and the pier. The port loop is centered at (220, 40), outer 200 x 140, road 20 m. Warehouse street is 16 m from the parking east edge through two corners to (200, -100). The pier is 14 m along y = -200 from x = -250 to 250, with a barrier on the water side. The hill is four railed slopes from (-60, 60) to the summit slab at (-260, 180, 30). Connectors join parking, the warehouse street, the port, the pier, and the hill.

A plain `Build.bat` failed in 17.57 seconds: `Unable to build while Live Coding is active`. `UnrealEditor` and `LiveCodingConsole` were open for the other project, and the mutex is named from `UnrealEditor.exe`, so it blocks every project on this engine. UHT had already succeeded. Retry with `-NoHotReloadFromIDE` (this skips the mutex; it is not `-LiveCoding`): `Result: Succeeded`, 53.20 seconds, `[3/5] Link [x64] UnrealEditor-DriftSignal.dll`. The editor was not launched. The district was not viewed.

## 2026-11-18 — Graybox signal spots

`FDSGrayboxSignal` is an editable array on the builder. `BeginPlay` calls `UWorld::SpawnActorDeferred<ADSSignalZone>`, assigns a `NewObject<UDSSignalData>` owned by the zone, sets `Radius` in centimetres, then `AActor::FinishSpawning`. Static and clear sounds are left null. `ADSSignalZone::ApplyAudio` already checks `StaticSound` and `ClearSound` before `Play`, so a null sound does not start audio. `SetSound` takes `USoundBase*` and is only reached with those nulls from the zone's own `BeginPlay`.

Labels are transient `UTextRenderComponent`s, font `/Engine/EngineFonts/Roboto.Roboto` (`SetFont`, `SetText`, `SetWorldSize`, `SetHorizontalAlignment` from `TextRenderComponent.h`). They are rebuilt in `OnConstruction`, so they show in the editor without a play session. They are not saved into the level.

Spots, meters from the parking center: First Contact (0, 0, 1) DEEP radius 40; Harbor Static (140, -20, 1) MID radius 35, on the port's south road; Concrete Echo (90, -100, 1) SHALLOW radius 30, the warehouse corner; Switchback (-40, 100, 12) DEEP radius 30, the second hairpin; LAST TRANSMISSION (-260, 180, 31) MID radius 25, `bIsLastTransmission` true. Lock time is 2 seconds on each.

Link: `Result: Succeeded`, 25.34 seconds, `[3/5] Link [x64] UnrealEditor-DriftSignal.dll`, flag `-NoHotReloadFromIDE`. The other editor was still open. This editor was not launched, and the spots were not seen in a viewport.

## 2026-11-18 — Graybox editor notes

`Documentation/M3_GRAYBOX.md` records the layout, the hill grades, the five signal coordinates, and the click path: Empty Level (not Empty Open World), save `Content/DriftSignal/Maps/Graybox`, add Directional Light, Sky Atmosphere, Sky Light, and Exponential Height Fog, place `ADSGrayboxBuilder` at `(0, 0, 0)`, place Player Start at `(0, 0, 100)` cm, and set the GameMode override to `BP_VehicleAdvGameMode`. No code changed, so this step was not compiled. The map was not created from here.

## 2026-11-18 — Procedural radio

`USoundWaveProcedural` in 5.8 exposes `QueueAudio(const uint8*, int32)`, `GetAvailableAudioByteCount`, and `ResetAudio`. The constructor sets `SampleByteSize` to 2. `USoundWave::GetGeneratedPCMDataFormat` returns `Int16`, and `SetSampleRate(uint32)` is on `USoundWave`. `bLooping` makes `GetDuration` report a looping sound.

`UDSProceduralRadio` is a `UObject` owned by the zone. It builds one looping mono wave at 22050 Hz and queues at most 80 ms. White noise runs through a one-pole lowpass. The carrier is `440 + (hash % 221)` Hz with an 8 Hz wobble. Clarity 0 is static, clarity 1 is the tone. `BeginChirp` sweeps 320–980 Hz for 0.4 s when the zone locks. Distance uses the pawn location against `Radius * 1.25`, and that gain is `UAudioComponent::SetVolumeMultiplier`. The component is not spatialized, so the falloff is not applied twice.

If `StaticSound` or `ClearSound` is set, `UsesAssetAudio` stays on the existing `ApplyAudio` path and the procedural object is not created.

`Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 58.38 seconds, `[4/6] Link [x64] UnrealEditor-DriftSignal.dll`. The editor was not launched, so the tone was not heard.

## 2026-11-18 — Signal beacons

`EmissiveMeshMaterial` is an unlit engine material. `FColoredMaterialRenderProxy` in 5.8 tints `GEngine->EmissiveMeshMaterial` with `NAME_Color`, so the parameter name is `Color`. `UMaterialInstanceDynamic::SetVectorParameterValue` uses that name. The asset path is `/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial`.

The mesh is `/Engine/BasicShapes/Cube`, scaled `(1, 1, 60)` and lifted 30 m so the base sits on the zone. Collision is off and it does not cast a shadow. `UPointLightComponent` is movable, `SetCastShadows(false)`, intensity 12000, attenuation 50 m, sitting 80 cm above the zone. `RefreshBeacon` runs from `OnConstruction`, the end of `BeginPlay` (after a saved lock is restored), and `Lock`.

`Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 48.34 seconds, `[3/5] Link [x64] UnrealEditor-DriftSignal.dll`. The editor was not launched, so the beam was not seen.

## 2026-11-18 — Frequencies and the last transmission

`UDSSignalSubsystem::GetLockedCount` and `GetSignalCount` count registered zones. The HUD formats that as `FREQUENCIES %d/%d` at the top right. On the graybox that denominator is 5.

`CanLockZone` returns false for `bIsLastTransmission` while any other registered zone is unlocked. The zone then skips the clarity step. `AHUD::Project` places `SIGNAL TOO WEAK` above that beacon when it is in front of the camera.

`NotifyLocked` stores `TransmissionText` when the locked zone is the last transmission. Empty text falls back to `LAST TRANSMISSION — message goes here`. The HUD fades a full-screen rect to alpha 0.92 over 2 seconds and reveals characters at 25 per second, wrapped near 46 columns. `APlayerController::WasInputKeyJustPressed(EKeys::Enter)` dismisses it only after the fade and the text are done. A lock loaded from the save slot does not start this, because `bEndingReady` is set only in `NotifyLocked`.

`FDSGrayboxSignal::TransmissionText` is copied onto the transient `UDSSignalData` at spawn. `Documentation/M3_GRAYBOX.md` says to edit that field on the LAST TRANSMISSION row.

The first link of this step failed (`DSHUD.cpp` `error C2662`, `DrawText` cannot be called from a const method). The retry after dropping `const` succeeded: `Result: Succeeded`, 15.71 seconds, `[3/5] Link [x64] UnrealEditor-DriftSignal.dll`. The editor was not launched, so the fade and the counter were not seen.

## 2026-11-18 — Title and pause overlay

The menu is canvas text on `ADSHUD`, using the same font and the radio colors (panel purple, blue selection, orange titles). No UMG widget was added.

`ADriftSignalPlayerController` creates four boolean `UInputAction`s and two `UInputMappingContext`s at runtime. `InputMappingContext.h` `MapKey` binds Up, Down, and Enter on the menu context, and Escape on a context that stays mapped. `UEnhancedInputComponent::BindAction` uses `ETriggerEvent::Started`. While a menu is open, the vehicle contexts are removed instead of calling `DisableInput`, because the car and the menu share the controller's Enhanced Input component. `bShouldPerformFullTickWhenPaused` stays true so pause input still ticks. Title does not call `SetPause`. Pause does.

`UGameUserSettings::SetOverallScalabilityLevel` is 0 Low, 1 Medium, 2 High. `ApplySettings(false)` keeps a command line from wiping the choice, then `SaveSettings`. `GGameUserSettingsIni` stores `DriftSignal.Menu` / `bGraphicsChosen`. Missing means the first run applies Low. `UKismetSystemLibrary::QuitGame` with `EQuitPreference::Quit` exits.

`ResetAllSignals` clears locked ids, ending flags, and the save slot `DriftSignalSignals`, then `ADSSignalZone::SetLockedState(false)` so beacons go orange. `GetLockedDisplayNames` feeds the frequencies page. If the ending is no longer ready, the HUD clears its typewriter clock so the next lock can play it again.

`Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 106.39 seconds, `[6/8] Link [x64] UnrealEditor-DriftSignal.dll`. The ending-clock follow-up: `Result: Succeeded`, 10.04 seconds, `[2/4] Link [x64] UnrealEditor-DriftSignal.dll`. The editor was not launched.

## 2026-11-18 — Dev console commands

`FAutoConsoleCommandWithWorldAndArgs` takes a name, help text, and `FConsoleCommandWithWorldAndArgsDelegate` (`const TArray<FString>&`, `UWorld*`). The four commands are registered only when `UE_BUILD_SHIPPING` is off. A C++ function cannot be named `ds.Goto`, and UHT refuses `UFUNCTION` inside a preprocessor block, so there is no `Exec` function. The console names are the auto commands.

`ds.Goto` is 1-based over `UDSSignalSubsystem` registration order, which is graybox spawn order. `SetActorLocationAndRotation` uses `ETeleportType::TeleportPhysics`. The root primitive then gets `SetPhysicsLinearVelocity` and `SetPhysicsAngularVelocityInRadians` of zero, and the Chaos movement inputs are cleared.

`ds.Respawn` walks every `ADSGrayboxBuilder` road. World points are `GetActorTransform().TransformPosition(PointMeters * 100)`. `FMath::ClosestPointOnSegment` picks the nearest point. The car is placed 120 cm above that point, yaw along the segment, pitch and roll zero. With no road, it uses the first `APlayerStart`.

`UnlockAllExceptLast` calls `SetLockedState(true)` and `SaveLockedIds`. It skips `bIsLastTransmission` and does not call `NotifyLocked`, so the ending stays off.

The first compile of this step failed in UHT (`DriftSignalPlayerController.h` lines 124–133). The retry linked: `Result: Succeeded`, 30.13 seconds, `[3/5] Link [x64] UnrealEditor-DriftSignal.dll`. The commands were not typed in a session.

## 2026-11-18 — Windows packaging script

`RunUAT.bat` in this 5.8 install accepts `BuildCookRun` with `-clientconfig`, `-archivedirectory`, `-map`, and `-prereqs` (`ProjectParams.cs`). `-map` is added to `MapsToCook`, so passing only `/Game/DriftSignal/Maps/Graybox` keeps VehicleBasic, the offroad map, and the time-trial map out of the cook. Dependencies of Graybox still cook.

`Content/DriftSignal/Maps/Graybox.umap` is not in the repo yet. The script will fail until that level is saved. `DefaultEngine.ini` still starts the editor on VehicleBasic. The bat passes `-ini:Engine:[/Script/EngineSettings.GameMapsSettings]:GameDefaultMap=...` so the packaged startup map is the district without editing that ini.

No C++ changed, so this step was not compiled. The bat was not executed, so there is no archive size and no elapsed time. `Documentation/PACKAGING.md` says so.

## 2026-11-18 — Signal hardening

Checked the signal zone, subsystem, clarity step, graybox builder, procedural radio, beacons, HUD, ending, title/pause, and dev commands. Findings:

- Title does not pause the world, and the car spawns inside First Contact, so the procedural radio started under the title. Pause freezes actor ticks, so a radio that was already playing never reached the code that stops it. Fix: `SilenceZones` runs when driving input is removed, and `AllowsTransmission` makes a later tick refuse to restart audio or add clarity while the menu is up or the world is paused.
- Two overlapping zones both called `SetObservedSignal`, so the HUD followed whichever ticked last. Fix: `IsClosestOccupiedZone`. An equal distance keeps the earlier registration.
- `NotifyLocked` armed the ending again if a second last-transmission id locked in the same session. Fix: arm it only when `bEndingReady` is still false. `Lock` and the save-id check already ignore a repeat of the same id.
- A zone with no `SignalData`, a missing world, or a dead overlap used to keep walking into audio calls. Fix: those ticks silence and clear the observed id. `FindPlayerInside` skips invalid pawns. `UnlockAllExceptLast` skips a blank id.
- Reset during pause called `SetLockedState(false)` but left a locked asset sound running, because the zone was not ticking. Fix: unlocking silences.
- Graybox signals used world coordinates while the road meshes are relative to the builder. Moving the builder left the radios behind. Fix: spawn with `GetActorTransform().TransformPosition`. `EndPlay` destroys the spawned zones and clears `bSignalsSpawned`, so a second `BeginPlay` on that actor does not register a second set.
- Procedural samples are generated on the game thread. `USoundWaveProcedural::QueueAudio` copies into a `TQueue`, and `ResetAudio` only sets `bReset` for the audio thread. `QueueFrame` now returns immediately when the radio is stopped, so a stop and a queue do not run on the same call.

Checked and left as they are: the dev commands store no `UWorld` (the console passes the current world). `UDSSignalSubsystem::Initialize` loads the save once per world, and a PIE restart creates a new world. A possessed pawn swap goes through `OnPossess`. A locked asset transmission still plays after you drive out of the sphere; the procedural radio already falls off with distance.

`Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 78.23 seconds, `[7/9] Link [x64] UnrealEditor-DriftSignal.dll`. The editor was not launched.

## 2026-11-18 — Signal gating tests

`FDSSignalRules` is a plain struct. `CanLockLastTransmission` is true when the locked-other count is at least the other-signal count. `Count` ignores `NAME_None` and ignores a locked id that is not registered. `NoteNewLock` moves Idle to Showing only for a last transmission. Showing and Dismissed do not replay. `Dismiss` closes Showing. `Reset` returns Idle.

`UDSSignalSubsystem::CanLockZone`, `GetSignalCount`, `GetLockedCount`, `NotifyLocked`, `DismissEnding`, and `ResetAllSignals` call those functions. The automation names are `DriftSignal.Signals.LastTransmissionOpen`, `DriftSignal.Signals.Count`, and `DriftSignal.Signals.Ending`, next to the existing `DriftSignal.Clarity.*` tests.

`Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 36.02 seconds, `[5/7] Link [x64] UnrealEditor-DriftSignal.dll`, including `DSSignalRulesTests.cpp`. `UnrealEditor-Cmd` was not launched, so the tests were not executed.

## 2026-11-18 — Handover notes

`CLAUDE.md` now lists the live classes, the Build.bat line with `-NoHotReloadFromIDE`, the `ds.*` console entries, and which tests have run. `TECHNICAL_ARCHITECTURE.md` replaces the M0 "planned classes" section with the vehicle, signal, HUD, and packaging paths that are in the source. `Documentation/TEST_PLAN_M3.md` is the numbered editor pass from the empty level through packaging. No code changed, so this step was not compiled.

## 2026-11-18 — Visible signal rings

Playtest `drift_20261118_160115.csv` drove through Harbor Static, Switchback, and First Contact without a drift inside them. The spheres were unmarked and, at about 100 km/h, small.

`ADSSignalZone` builds two instanced cube rings with no collision, using `EmissiveMeshMaterial` parameter `Color`. The outer ring is the signal color. The inner ring is the same color at 35% and sits at half the radius. A line trace down onto `ECC_WorldStatic` puts both on the road; if the trace misses, they sit 15 cm above the actor. `RefreshBeacon` recolors them with the beacon. `PlaceBeaconOnRim` moves the column and the light to `Radius - 50` cm on local +X, so the spawn camera is not inside the column.

Default radii in `ApplyDefaultLayout` are 60, 52.5, 45, 45, and 37.5 m. A builder already saved with 40, 35, 30, or 25 m multiplies those exact values by 1.5 at `BeginPlay` on the play copy. That does not edit the map. First Contact still at `(0, 0, 1)` moves to `(radius + 8, 0, 1)`, so a Player Start at the origin with yaw 0 is about 8 m outside the ring and facing it. An edited radius or an edited First Contact location is left as saved.

`ADriftSignalPlayerController::SetupInputComponent` is where `UDriftSignalUI` was added. While `ds.HUD` is not 0, that widget is not created. `ds.HUD 0` still creates it.

`package_win64.bat` prefers `Content/DriftSignal/Graybox.umap` and otherwise uses `Content/DriftSignal/Maps/Graybox.umap`. It exits before UAT if neither file exists. The script was not run.

The attach warning was a static instanced mesh attached to a movable root, then switched to static. The root is static first, each mesh is set static, and then it attaches. Runtime labels stay movable on that static root.

`Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 73.67 seconds, `[5/7] Link [x64] UnrealEditor-DriftSignal.dll`. The editor was not launched.

## 2026-11-18 — Session summary

`UDSDriftComponent::CloseTelemetry` writes `summary_<timestamp>.txt` beside the CSV it just closed, then prints the same lines with `UE_LOG(LogDriftSignal)`. Drift counts and durations come from the existing session counters. Band time and per-signal time are accumulated each tick and do not change drift detection. A lock that was already true on the first look is "already saved". A lock that flips during the session stores `SessionTime`. Wrong-band share is drifting-inside time whose band is not the signal's required band, divided by drifting-inside time.

`analyze_telemetry.py --latest` picks the newest `drift_*.csv` under `Saved/Telemetry` from the working directory or the repo root. Per signal it sums sample gaps for that `signal_id`, the subset whose state is DRIFT, the max `clarity`, and the drift-band mix. The CSV has no required-band column, so the script does not invent a wrong-band percentage.

`Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 44.61 seconds, `[4/5] Link [x64] UnrealEditor-DriftSignal.dll`. The editor was not launched, so no summary file was written from a session. `python -m py_compile Tools/analyze_telemetry.py` succeeded.

## 2026-11-18 — Playtest log and build stamp

`DriftSignal.Build.cs` runs `git rev-parse --short=7 HEAD` from the project directory and adds `DS_GIT_HASH`. A missing git, a failed exit, or a non-hex answer becomes `unknown`. `DriftSignal.h` defines the same fallback if the module is built without that entry.

`WriteSessionSummary` appends to `Documentation/PLAYTEST_LOG.md` only when `UE_BUILD_SHIPPING` is off. The heading is the local date and time, `DSDrift::DebugBuildTag` (`v11`), and `DS_GIT_HASH`. The file is created with a short header when it is missing. The hash baked into a binary is HEAD at compile time, so it matches the previous commit until the next build.

`ADSHUD::DrawMenuOverlay` draws that stamp at the bottom left, scale 0.85, text color at alpha 0.45.

`Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 94.29 seconds, `[5/7] Link [x64] UnrealEditor-DriftSignal.dll`. The other editor was left running. This session was not played, so `PLAYTEST_LOG.md` has only its header.

## 2026-11-18 — Graybox drift pads

Playtest `summary_20261118_181117.txt`: First Contact locked from a 7.35 s drift on the open slab. Concrete Echo had 30.7 s inside, 1.3 s drifting, 95% wrong band; the car was on a 16 m street between 12 m walls. Switchback had 13.1 s inside and no drift on a 12 m sloped road.

`FDSGrayboxPad` is a flat slab whose `CenterMeters.Z` is the driving surface. `AddPad` adds one instance of the pad's part, then, when `bEdgeRails` is on, walks the four edges. For each edge it collects every road start or end within `PadEdgeToleranceMeters` (0.5) of that edge line and of the pad height, cuts a gap of that road's width, and adds rail spans for what is left. Rails sit on the slab, not past the edge. Corners overlap by one rail thickness.

`WarnSignalsOffPads` runs at BeginPlay after `ExpandSavedSignalDefaults`. A signal fits when one pad holds its ring with `SignalPadMarginMeters` (10) to each edge and the signal is 0–3 m above that pad's surface. Otherwise it logs a `LogDriftSignal` warning. It does not move anything.

Layout numbers are in `M3_GRAYBOX.md`, and the sketch there is generated from the same rectangles. Margins (x / y): First Contact 14 / 17, Harbor Static 10 / 18, Concrete Echo 11 / 16, Switchback 11 / 11, LAST TRANSMISSION 11 / 11. Grades: 12 / 200, 7.2 / 120, 10.8 / 180, all 6.0%. The Player Start at the origin is 10 m west of the First Contact ring.

`Content/DriftSignal/Graybox.umap` has no builder labels in it (searched for road and signal names), so the placed builder is not storing its own arrays. The new class defaults should load into that map without editing it. If the builder in the map was edited by hand after that commit, those edited rows win.

None of the new radii is 25, 30, 35, or 40 m, so `ExpandSavedSignalDefaults` leaves them alone.

`Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 35.65 seconds, `[4/5] Link [x64] UnrealEditor-DriftSignal.dll`. No editor was running. The layout was not opened in the editor and not driven.

## 2026-11-18 — Night look

Owner request: night port city, dark purple ground and sky, electric blue lights, orange only for signals, wet asphalt, light fog, no Lumen or ray tracing by default, few dynamic lights, scaled by Low / Medium / High.

New classes: `ADSNightLook`, `UDSNightLookSettings`, `UDSLampLightPool`, plus the `DSLook` material loader namespace. Engine APIs used were checked in the 5.8.4 headers: `UDirectionalLightComponent::SetDynamicShadowDistanceMovableLight`, `SetDynamicShadowCascades`, `SetAtmosphereSunLight`; `USkyLightComponent::SetCubemap`, `SetLowerHemisphereColor`, `SetRealTimeCapture`, `SourceType` `SLS_SpecifiedCubemap`, `bLowerHemisphereIsBlack`; `UExponentialHeightFogComponent::SetFogInscatteringColor`, `SetSecondFogData` with `FExponentialHeightFogData` (`Rendering/ExponentialHeightFogData.h`), `SetVolumetricFog`; `FPostProcessSettings` override flags for exposure, bloom, tint, saturation, contrast, vignette, `DynamicGlobalIlluminationMethod`, `ReflectionMethod`, and SSR intensity and quality; `ULocalLightComponent::SetIntensityUnits` with `ELightUnits::Candelas`; `USpotLightComponent` cone setters; `UGameUserSettings::GetOverallScalabilityLevel`; `FPackageName::DoesPackageExist`.

Manual exposure: `CalculateManualAutoExposure` in `PostProcessEyeAdaptation.cpp` uses EV100 0 when `AutoExposureApplyPhysicalCameraExposure` is off, then the exposure compensation bias. The default bias is +3. Moon 1.5 lux, lamps 220 cd at 7.5 m, neon emissive 0.6. These are first guesses from that math, not values seen on screen.

The sky has no `USkyAtmosphereComponent`. Height fog is drawn on sky pixels, so the horizon takes the fog color and the zenith gets the thin second layer. Sky atmosphere `CreateRenderState` and the fog and sky light paths check `GetVisibleFlag`, so the other-sky turn-off uses `SetVisibility(false)`.

Material creation needs the editor (shader compile), so the code loads `/Game/DriftSignal/Materials/M_DS_*` only if the package exists. The project has Substrate on; the steps name `Substrate Unlit BSDF` and `Substrate Slab` (display names from `MaterialExpressionSubstrate.h`) and the legacy pins as a fallback.

Lamp placement in a stdlib Python copy of the rules gives 73 lamps on the default layout, 4 skipped on pads and 4 on other roads. The C++ count was not seen.

`DefaultEngine.ini` renderer changes need an editor restart and a shader recompile. `GrayTextureCube` is loaded through `ConstructorHelpers` in the night look constructor; it is engine content, and whether a Shipping cook includes it has not been checked.

`Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, first build 43.70 seconds, `[9/10] Link [x64] UnrealEditor-DriftSignal.dll`, no compiler warnings in the filtered output. No editor was running. Nothing here was opened in the editor or played.

## 2026-11-18 — Darker night fog

Owner screenshot of the title over the Graybox with `ADSNightLook` placed: sky, ground, and buildings all light lavender, low contrast. The HUD title overlay is a dark rectangle, so it was not the cause. With manual exposure at EV100 0 and +3 compensation, a fog inscattering color of 0.10/0.06/0.20 ends up near 0.7/0.4/1.3 on screen before tonemapping. The `M_DS_WetAsphalt` the owner made (roughness 0.12) reflects that sky, so the ground near the car was light too.

New defaults aim for about 0.1 on screen at the horizon: fog color 0.016/0.009/0.032, density 0.02, start 25 m, max opacity 0.85, second layer 0.0015 with falloff 0.01. A `DA_NightLook` asset, if one exists, keeps its own saved values and needs the same edit.

`Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 35.68 seconds, after the owner closed the editor. Not seen on screen.

## 2026-11-18 — Darker ambient, softer beacons

Owner screenshots after the fog fix: sky dark purple, ground near the car still around 0.4-0.5 on screen. The ground albedo is about 0.045, so that light was not diffuse. The sky light lights a flat gray cubemap tinted 0.3/0.2/0.5 at intensity 0.6, which at +3 exposure is roughly 0.6-1.0 on screen. Wet asphalt (roughness 0.12) reflects that uniform environment, and at the low chase-camera angle Fresnel is high, so the road shows most of it. The car showed the same flat light on all sides.

Sky light intensity is now 0.08. The moon goes to 2 lux so the car and walls get a lit and a dark side.

The beacon point light was `SetIntensity(12000)` with a 50 m radius from before the night look, in whatever units the CDO had (the project sets `r.DefaultFeature.LightUnits=2`). It now sets `ELightUnits::Candelas` and reads `BeaconLightCandelas` (250) and `BeaconLightRadiusMeters` (35), both in the constructor and in `RefreshBeacon`. Ring and column emissive multiply the signal color by `RingEmissiveScale` (0.35, inner ring another 0.35) and `BeaconEmissiveScale` (0.45). Graybox zones are spawned transient, so the new defaults reach them without a map edit.

`DA_NightLook` had no saved overrides when last checked, so it follows the new class defaults.

`Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 29.23 seconds. Not seen on screen.

## 2026-11-18 — Lamps and neon actually built, darker moon

Frames every 3 s from the owner's 37 s recording (ffmpeg, 1280 wide). None showed a lamp pole or a roof strip. `Graybox.umap` contains the string `PartMeshes` and none of `LampPole`, `LampHead`, `Neon`. The builder's `PartMeshes` was a saved `UPROPERTY`, so loading replaced the constructor's twelve-entry list with the saved nine. `AddPart` checks `IsValidIndex`, so lamps and neon were dropped without a message. `RefreshPartMeshList` now runs at the top of `EnsureMeshAndMaterials`, matching each `EDSGrayboxPart` to the component named by `DSGraybox::PartName`, and the property is `Transient`.

Containers rendered white on the moon side. `BasicShapeMaterial.uasset` has one `MaterialExpressionVectorParameter`, and the strings in it include both `Color` and `BaseColor`. The white result means the parameter is `Color`; the builder had always set `BaseColor`, so BasicShape parts never took their colors, before the night look too. Both names are set now.

Ground near the car read around 0.4-0.5 on screen. At +3 exposure, 2 lux on 0.04 albedo is about 0.17 linear, which the sRGB output shows near 45%. That is daylight-dark, not night. The moon is now 0.3 lux, about 0.03 linear on the ground. Lamps (220 cd at 7.5 m) give about 0.3 linear under each head, so pools should stand out.

`Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 28.75 seconds. Not seen on screen.

## 2026-11-18 — Facades and hill supports

Frames every 4 s from the owner's 20:55 recording. Lamps stand along the roads and the hill, with light pools on the wet road. Roof neon outlines the warehouses, the ground is dark, and containers are no longer white. Walls facing away from the moon were close to black with no detail, so a 60-120 m wall gave no sense of size. The hill legs and hairpin pads were thin slabs in the air.

`AddFacades` works in each Building box's own frame and rotates with it. Each wall is split into `round(length / PilasterSpacingMeters)` equal bays with a pilaster at every bay edge. Windows sit centered in each bay, `floor((bay - pilaster - 1) / WindowPitchMeters)` per row, skipped when a row would reach the roof neon. Whether a window is lit comes from `HashCombine` of the building, face, row, bay, and slot, so the pattern is the same every play. Walls of at least `DoorMinWallMeters` get a door panel (Curb part) and a small LampHead box above it in odd bays. `Window` is a new emissive part (index 12). `RefreshPartMeshList` picks up its component by name, so the saved level needs no edit.

`AddSupports` puts a Curb-part pillar every `PillarSpacingMeters` along any road whose higher end is at least `PillarMinHeightMeters` up, from the ground to the slab underside, plus five per raised pad (four inset corners and the center). `IsLampBlocked` at ground height keeps pillars off ground roads, ground pads, buildings, and yards.

Sky light 0.15 and beacon glow 0.2 are guesses from the last frames, not measured. Window and pillar counts were not computed.

`Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 27.18 seconds. Not seen on screen.

## 2026-11-20 — Imported models over the graybox

Owner added 19 Fab packs. On 2026-11-18 most of them existed only under `Saved/Autosaves/Game/Fab`, Megascans at 8K (about 800 MB each); the owner saved everything on 2026-11-20. Content now holds Factory Pack (2.1 GB, mostly 4K), Megascans (3.2 GB, 8K), and the smaller packs. Not in the project: Modular Industrial Hall Shell, Shipping Container PBR, Containers, Freight shipping container - Rusted, Rusty Metal Barrel.

Python scripting is off in this project (`PythonScriptPlugin` is `EnabledByDefault: false`), so numbers came from the asset-registry tags stored in each .uasset header: `Triangles`, `ApproxSize`, `Dimensions`, `LODGroup`. A stdlib script read them for 588 assets. Examples: `SM_full_hall` 7,362 triangles, 30.1 x 30.2 x 8 m; `SM__Container` 429 triangles, 5 x 12.1 x 4 m; chain link fence 347,680 triangles; Megascans 3D meshes are Nanite. Megascans surface instances parent `/Game/Fab/Materials/Standard/M_MS_Srf`, whose name table has `Tiling` and `Max Roughness`; those names were not seen working in the editor.

Logo and text check: images embedded in the texture assets were pulled out where present (256 px). Factory Pack decals read HALL 01 to HALL 05 and OIL, no brands. The Neon Signs texture carries Chinese or Japanese characters that are unreadable at that size. The LED sign and vending machine textures had no embedded image to check. Those three are not placed.

Texture cap: `UDeviceProfile::ValidateTextureLODGroups` sorts the profile's own list by group and inserts every missing group from the parent, so a duplicate entry would shift every later group. `[Windows DeviceProfile]` in Base has no texture groups, so listing only World, WorldNormalMap, and WorldSpecular there (enum values 0 to 2) at `MaxLODSize=2048` leaves the rest to GlobalDefaults. WindowsEditor inherits Windows. Megascans and Factory textures report `TEXTUREGROUP_World`.

Collision does not depend on any third-party mesh: the dresser hides replaced part meshes with `SetVisibility(false)`, which keeps their boxes blocking. Bollards, barrels, and pallets get hidden cubes from their bounds.

Street light pivot is taken as the foot of the pole and the arm as the mesh's +Y; `StreetLightYawOffset` turns it if that is wrong. Neither was seen.

`Build.bat -NoHotReloadFromIDE`: first `Result: Failed` (C2664 on a non-literal `FString::Printf` format, C4458 `Bounds` hides `USceneComponent::Bounds`, C2672 `FMath::Max3` with double and float). After the fix, `Result: Succeeded`, 6.34 seconds. Not opened in the editor and not played.

## 2026-11-20 — Hall Shell warehouses, mixed containers, rusty barrels

Header tags: `SM_Container40F` 2.43 x 12.22 x 2.63 m and 12,344 triangles, `SM_Container20F` 2.45 x 6.09 x 2.63 m. The yard slot is 12 x 2.5 x 2.6 m, so a 40 ft fits at almost scale 1 and two 20 ft fit end to end with a 0.15 m gap. Lucas's `containers` is one 37,248-triangle mesh, 17.44 x 6.05 x 2.59 m, with six colored materials: six 20 ft containers side by side. Freight Rusted is 12.85 x 6.70 x 5.93 m, not a single standard container. Both are `PlacedProps` at native scale on open ground at (295, -163), (322, -172), and (274, -182) m, clear of Warehouse C (y >= -150) and the pier roads (x 243-257, y <= -193).

The Hall Shell's three ready-made halls are Blueprints (`BP_Showcase_Shell_Hall_*`), not static meshes, so the dresser assembles each warehouse box from pieces instead: `SM_ShellWallRibbed400x600_01`, `SM_ShellWallGroundPlinth400x200_01`, `SM_ShellTrimCornerFlashing_400_01`, `SM_ShellRoofEavesCladding_800_01`, `SM_ShellDoorRoller600x600_01`, `SM_ShellFloor400x400_01`. Each piece is fitted to its slot by bounds, so the meshes' pivots do not matter. Which side of the wall panel is the ribbed outside was not checked; `bFlipHallWalls` turns all of them.

Texture check on the new packs (embedded images, 256 px): Sayantan has small ID-plate markings and no logo; Lucas's six color sheets show no text; Freight Rusted has large white characters on the side that cannot be read at that size.

`Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 64.93 seconds, `[6/7] Link [x64] UnrealEditor-DriftSignal.dll`. Not opened in the editor.

## 2026-11-20 — MCP bridge and night look tuning

Setup. The connected editor was checked to be DriftSignal: `/Game/DriftSignal/Materials/M_DS_*` and `BP_DS_SportsCar` exist. `bAutoStartServer` is `UModelContextProtocolSettings` (`config=EditorPerProjectUserSettings`), written through the Config Settings toolset to `Saved/Config/WindowsEditor/EditorPerProjectUserSettings.ini`. `ModelContextProtocol` declares Runtime modules, so it needs `TargetAllowList: Editor`. `AllToolsets` is already `EditorOnly` and got the same entry anyway.

Graybox state. `DSGrayboxBuilder_1` and `DSNightLook_1` are in the saved map. The log says "Night look found 73 street lamps." `DSNightLook_1.Settings` was None. `DA_NightLook` held exactly the class defaults. `Dressing` was None, and there was no dressing asset. Fab meshes (Hall Shell walls, containers, street lights, barrels) and the Megascans surfaces showed in the captures. Map check warns that `M_Wooden_Pallet` (third-party, git-ignored) is missing the Instanced Static Meshes usage flag; it was not changed.

The save slot had all six ids locked, so every ring and beacon was blue. The slot was copied to `Saved/MCPShots/savebackup`, `ds.ResetSignals` was run in PIE to see the orange state, and the copy was put back afterwards (byte-identical).

How the pictures were made. In the editor viewport, `stat fps` and `stat unit` typed in the Output Log console did not draw in the PIE viewport capture. FPS came from `startfpschart` / `stopfpschart` instead. Frames are `HighResShot 1920x1080` after `ShowHUD`, one per `ds.Goto N`, plus a PIE start on Warehouse street B (50, -110 m). PIE first started at "max tick rate 3" because the editor was in the background. `bThrottleCPUWhenNotForeground` was turned off for the measurements and back on afterwards. Shots are in `Saved/MCPShots/before` and `Saved/MCPShots/after` (not in git).

Findings. The engine scalability level is Low (`sg.ShadowQuality 0`). That gives `r.SSR.Quality 0`, so `FDSNightQuality::bScreenSpaceReflections` on Low does nothing; a trial with it on was reverted. `MI_sfrofg0a` exposes `Max Roughness`, so the dressing value reaches the road. Lamps at 700 cd and at 450 cd both left the car body orange. The cause is the paint under any bright light, not the lamp color. Warehouse walls facing the moon still read light grey.

Not checked: Medium and High quality, a driving run, the packaged game, and the target RTX 3050 laptop.

## 2026-11-21 — Night sky sphere, fog cutoff, Medium first run

Sky. Before this, the fog inscattering color was the sky, so it read as flat purple. Engine content checked on disk: `/Engine/EngineSky/SM_SkySphere` (about 82 m across per the asset tags, 3,968 triangles), `T_Sky_Stars` (512 px DXT1), `T_Sky_Clouds_M` (2048x1024 grayscale). `UExponentialHeightFogComponent::FogCutoffDistance` ("Scene elements past this distance will not have fog applied") and `SetFogCutoffDistance` are in `ExponentialHeightFogComponent.h` in 5.8. `ADSNightLook` hides only directional lights, sky lights, height fog, and sky atmosphere at BeginPlay, so a static mesh sky is untouched.

`M_DS_NightSky` was built through MCP: unlit, `bIsSky`, two-sided, one `MaterialExpressionCustom` with 12 inputs. The node takes `CameraVectorWS`, six vector parameters (ZenithColor, HorizonColor, CityGlowColor, CloudColor, MoonDirection, MoonColor), two scalars (StarIntensity 0.9, CloudAmount 0.7), two texture objects, and Time. The Custom node's `Inputs` array could not be set in one write ("elements changed alongside the size change"); it was renamed in place, then grown by one each time. Stars use a lat-long UV tiled 16x8. A first pass at 6x3 gave large blobs, and the moon halo was too big; both were reduced. The moon is a disk at about 1.2 degrees, 15 degrees up, at the yaw of the moon light. The light itself is 45 degrees up.

`MoonDirection` is a hand-set copy of `MoonRotation`. Changing the moon yaw in `DA_NightLook` needs the material parameter changed too.

Car. `SKM_SportsCar` only has WorldGrid; the body is `chassis_Main` (`SM_SportsCar`, slot 1 `MI_SportsCarBody`, Paint Tint (1, 0.095, 0)). That tint, not the lamps, was the orange. Tints tried: 0.11 metallic 0.85 (black at night), 0.55 metallic 0.4 (white under lamps), then 0.42.

C++ (editor closed by the owner): `FirstRunGraphicsLevel` on the controller, `FogCutoffDistanceMeters` on the settings asset. Build succeeded. To exercise the first-run path, `[DriftSignal.Menu] bGraphicsChosen` was removed from this machine's `Saved/Config/WindowsEditor/GameUserSettings.ini` while the editor was closed. A backup is in `Saved/MCPShots/savebackup`. PIE then applied the `@1` scalability sections and wrote the flag back. `sg.ShadowQuality 1`, `r.SSR.Quality 2`, `r.ScreenPercentage 71`, `r.AntiAliasingMethod 4`, GI 0, `r.RayTracing 0`. The MCP server answered after the editor restart without a manual start, so auto start works.

Shots (`Saved/MCPShots/sky_before`, `sky_after`): start, Harbor Static, LAST TRANSMISSION, Warehouse street B. Before is the 2026-11-20 Low pass. After is Medium in a 1920x1080 floating PIE window. `stopfpschart` in the floating window reported render thread 0.00 ms, so that number is not used. The signal save slot was reset for the orange state and put back byte-identical afterwards. The PIE window size and the background throttle went back to 1280x720 and on.

Not checked: High quality, Low with the new sky, driving, the packaged game, the RTX 3050 laptop. `FogCutoffDistance` on the `DSNightLook_1.Fog` instance was also set to 500000 in the map during preview. The settings asset now sets the same value at BeginPlay.

## 2026-11-21 — Visual pass 2, stage A

Refs `Saved/PlaytestRefs/2026-11-21/ref_01..08` were matched to items in `PLAN_VISUAL_PASS_2.md`. Item 17 has no ref.

Headlights already existed on the BP from the template. They had `bVisible` false, 3000 unitless, shadows on, and were splayed ±30-40°. The IA_Headlights event in the graph has no body. Set through MCP on the `_GEN_VARIABLE` component templates. `M_SportsCarChasis` and `M_SportsCarBase` both expose `EmissivePower`; the chassis instance drives the glass masks, but the tail lights were never framed, so red tail lights are not confirmed.

Sky seams: the cloud UV was `d.xy / (h + 0.12)`, a planar projection that repeats `T_Sky_Clouds_M` in both axes. That texture tiles only horizontally, so every vertical wrap was a straight seam, the diagonal and triangle lines in ref_03/05/07. Now `u = azimuth * 2`, `v = 1 - elevation`, panning in `u` only. Moon disk `smoothstep(0.99993, 0.99996)` (about 0.6°), halo `pow(md, 3000) * 0.05 + pow(md, 200) * 0.004`, MoonColor 0.7.

Lamp pool: the old pool moved lights to the nearest N lamps every 0.1 s and only dimmed by distance to the cutoff. Driving past, lights jumped between lamps. Now each light keeps (lamp, wanted, level). An unwanted light fades to zero over `LampFadeSeconds`, is freed, and only then moves to an uncovered wanted lamp, starting dark. Intensity is `level * distanceFade`, smoothstepped. With 4 lights at Low, a lamp can wait up to `LampFadeSeconds` for a free light.

Lamp heads: the dresser hid the builder's emissive `LampHead` boxes when the street light mesh loaded, so no head ever glowed. `Street_Light_A_05` slots: `Street_Light_A`, `Street_Light_Glass`, `Light`. The `Light` slot is too small to read at distance, so the bulb MI goes on `Street_Light_Glass` (`StreetLightBulbSlot`, a dressing value). A_05's arm runs along X (95 x 16 x 307 cm), so `StreetLightYawOffset` is 90. `LampReachMeters` 2.3 matches the scaled arm, so the spot light sits under the head.

Pad lamps: `ComputeLamps` walks the four edges of every pad with `floor(length / PadLampSpacingMeters)` lamps, half a gap from each corner. Ground pads get the pole 1.3 m outside the edge; raised pads get it on the rail (`IsLampBlocked` got an own-pad index). Road junctions and other pads still block. First try at 55 m roads / 40 m pads gave 81 lamps, more than before; 65 / 70 gives 53.

Radio panel: layout offsets were written for a 148 px panel; they now scale by `PanelHeight / 148`. Outside a zone everything in the panel is multiplied by `PanelOutsideZoneOpacity` (0 = hidden). DRIFT/SPIN and SIGNAL LOCKED text still draw.

Tooling: the PIE floating window can come up while the main editor window is not listed by SlateInspector. Then `PressKey Tilde` opens the game console in the PIE window. One ProgrammaticToolset script used `time.sleep`; that stalls the game thread and was dropped. While clicking to focus PIE, one click landed in the level viewport and selected `DS_NightSkySphere`. Nothing moved; the map was dirty only from the builder edits.

Not checked: Low and High quality, driving past lamps (the fade was seen only standing still), the tail lights, the pause/graphics menus with the new panel.

## 2026-11-21/22 — Visual pass 2, stage B

Sign packs. Texture sources are Oodle-compressed in the .uasset (no embedded PNG), so text was read from close-up viewport captures of temporary actors placed 300 m up with a temporary point light (removed afterwards, map not saved in between). `Neon_Signs` is one 46,994-triangle mesh with three blade signs: vertical 泰格里斯 ×2 (Chinese for "Tigris"), round 抽煙 ("smoking"), and a white pill sign that reads mirrored from its lit side. The cluster mounts on its −X side. The `Cyberpunk_animated_japanese_LED_neon_sign` first frame reads 居酒屋 (izakaya). It is a skeletal mesh (`Object_12`) with a 16-frame `AnimSequence` plus a static frame (`Object_36`), also mounted on its +X brackets. The vending machine front reads "BLUE UP". On 2026-11-21 none were used and our own text signs were added instead. On 2026-11-22 the owner said to use the packs too. The two neon clusters and two vending machines are `PlacedProps` in `DA_DistrictDressing`. The LED sign is two level actors in the Signs folder (panel in `AnimationSingleNode` looping the sequence). All 12 `Neon_Signs` textures got `MaxTextureSize` 2048; that change lives in the git-ignored pack.

Text signs: `UTextRenderComponent` sets any font parameter on its material, so `M_DS_NeonText` is one FontSampleParameter (RobotoDistanceField, alpha into OpacityMask, clip 0.5) and VertexColor × `Intensity` into emissive. At intensity 8 and 2 every color tonemapped to white; 0.35 keeps the blue, pink, violet, and salmon readable.

Skyline: first build put the windows on the outward face. With yaw = angle + 90, local +Y points at the district, so windows sit at +depth/2.

Curbs use `IsLampBlocked` per 2 m sample, so they stop at pads, junctions, buildings, and yards. Warehouse street B has none because both edges touch walls.

MCP: the session's `unreal-mcp` client failed at start and did not come back after `/mcp` reconnect, although `initialize` on 127.0.0.1:8000 answered 200. Calls since then go through a small stdlib JSON-RPC client in the scratchpad (`initialize`, then `tools/call` → `call_tool`).

Not checked: driving over curbs, signal orange in PIE after `ds.ResetSignals`, the LED animation playing in PIE.

## 2026-11-22 — Visual pass 2, stage C: scan before lock

`ADSSignalZone` rewritten around `UDSSignalScanSettings`. The beacon column (60 m scaled cube) and both ring ISMs are gone. `BoundaryRing` stays as one ISM, filled from a precomputed `BoundarySegments` list as `RevealAlpha` rises. Instances are only added, never moved, so the sweep costs a few `AddInstance` calls per frame for 70% of 2.5 s. Zone lights are transient point lights created in BeginPlay at 0.8 × radius, starting opposite the antenna. The antenna lamp's point light is on only while the blink is on.

Input: the controller already builds boolean `UInputAction`s at runtime. `ScanSignal` is mapped to `ScanKey` (E) in `PauseContext`, the context that is never removed, and the handler returns unless the menu mode is `Playing`, so no new context is needed.

Testing through MCP: SlateInspector `PressKey` reaches the game only after a `Click` on the PIE window's content image; then E started the scan. After that click, `Tilde` no longer opened the PIE console in that session, and the main editor window was not listed, so `HighResShot` and `stopfpschart` could not be sent. The scanned frame is a SlateInspector `Screenshot` of the PIE window (window chrome included). `startfpschart` before the scan, then `StopPIE`, logged no chart.

## 2026-11-22 — Lock round test

`ds.UnlockAll` locks through the same path as a drift lock (save plus `SetLockedState(true)`), so it checks the locked look and the save/load. It skips the clarity climb. A real drift lock needs held keys. SlateInspector `PressKey` sends one press, so that climb, the lock fragment, and the ending stay owner checks. Shots `05`–`09` are in `Saved/MCPShots/pass2/C/after`. `08` shows the boundary partly swept in, and `09` shows the full ring. In none of them are the three blue zone lights clearly visible, probably because the headlights wash out the ground near the car. Their cull and intensity were not checked.

## 2026-11-24 — Brighter blue night

The purple came from two places. The sky's `CityGlowColor` had red above blue, and the old sky light color was 0.16/0.18/0.35. Exposure is fixed, so the whole frame scales with `ExposureCompensation`. 2.4 made the walls pale blue-grey and the neon strips lost contrast; 1.9 keeps the strips as the brightest thing on the walls. Raising exposure also raises the headlights by about 1.5×, which is why they dropped to 1500 cd. The fill light's job is diffuse readability of the body, so its specular is off. The hood highlight in the owner's shot 5 was its reflection.

The owner's 20:31 session (PLAYTEST_LOG) started from the save restored after the lock test, with every signal already locked. So "locked yes (already saved)" there does not show a fresh drift lock yet. A fresh lock needs `ds.ResetSignals` before driving.

## 2026-11-24 — Playtest by desktop control

The computer-use `hold_key` refuses chords ("presses more than one key in a single action"), and a batch runs its actions one after another. Short alternating holds of W, A, and Space ended in a spin to a stop, not a drift. The DS steering ramp smooths a pulsed A, but throttle and handbrake never overlap with it. Automated drift tests would need an input-injection path in code (for example a development-only console command that sets throttle, steer, and handbrake for N seconds). None exists. The editor's PIE floating window did not come to the front for desktop control, so PIE ran in the viewport instead.

The dresser only rebuilds on the builder's `OnConstruction`. Writing the `Signs` array did not re-dress the props; toggling `bUseDressing` off and on did. BeginPlay rebuilds anyway, so PIE always used the new data.

## 2026-11-24 — Weak last transmission and antenna lamp

Refusing the scan, rather than scanning and then not counting the drift, keeps the rule visible: the band appears only when drifting can work. `IsSignalTooWeak` is the one test, used by `BeginScan`, the clarity step, and the HUD. Assets cannot be saved during PIE (`save_assets`: "Asset does not exist"), so the lamp values were tried live in PIE (the zone reads `Settings()` every tick) and saved after `StopPIE`.

## 2026-11-25 — Pre-scan ring, marker, scripted input

`ShowPreScanRing` adds every Nth boundary segment and `ApplyRevealLook` tints it with `BoundaryPreScanShare` while the zone is neither scanned nor locked. `BeginScan` already cleared the instances and reset `ShownSegments`, so the sweep needed no change.

The box did not show in a top-down editor capture at first. It was there, a 1 m square seen from 250 m. A capture from the owner's view found it, and `find_actors` with bounds narrowed it to the builder. The sky sphere actor matched the same bounds.

`ds.Drive`: open-loop steps cannot react, and Chaos steering at 100 km/h barely turns the car, so the handbrake entry only worked around 60–70 km/h. The S/M/D hold mode steers from `UDSDriftComponent::CurrentBand`, with counter-steer having the same sign as the slip (`IsCounterSteer`). It was built but never got a sustained drift in the few runs tried.

While switching to the editor, `open_application` with the display name started a second, project-less `UnrealEditor.exe` instead of focusing the open one. Stopping it was refused by the permission classifier, so the owner was asked to close it.

## 2026-11-25 — Audio generation

fal's TTS page has a Streaming toggle. With it on, the result is a stream and not a stored file, so it was turned off for the runs that were kept. Demucs `htdemucs_6s` was run on the CassetteAI track to get stems, because the music model gives only a stereo mix. ffmpeg `volumedetect` was used to check each stem before deciding the layer order: guitar measured -63.9 dB mean, so the model put almost nothing there. UE 5.8 imports MP3 (`SoundFactory.cpp` lists `mp3`), so the voice lines stay MP3. The source files sit in `RawAudio/`, not under `Content/`, so auto-import does not pick them up before they are imported on purpose.

## 2026-11-25 — Music director and fragments

The stems stay playing at volume 0 instead of starting when their lock arrives. That keeps them sample-aligned without Quartz. It needs Virtualization Mode Play When Silent on the assets: the default `Restart` virtualizes a silent looping sound and restarts it from 0 when it becomes audible, which would put it out of step.

The fragment is a separate field (`LockFragment`), not `ClearSound`. A `ClearSound` switches the zone to asset audio, which turns off the procedural static, and replays the clear sound while the player stays in a locked zone.

MCP has no import tool. Copying the files into `Content/` triggers the content-folder watcher. Its "N changes … import them?" notification needed the SlateInspector click and then Enter on the focused button. The status-bar Cmd box now needs a `Click` before `Type`; `Type` alone returned false.

The first PIE check ran with the editor in the background at about 3 fps. The duck level said a fragment was playing while the active sound list did not show it. With `bThrottleCPUWhenNotForeground` off, the fragment showed up in the list (`SW_Voice_ConcreteEcho - FragmentAudio`, 1.0) and the numbers lined up. The setting was restored afterwards. `ds.ResetSignals` at the end left `Saved/SaveGames` empty.

## 2026-11-25 — Sea and recovery

The builder's `Boxes` in the map had moved away from the C++ defaults: the map has `Sea` (4 km wide, at z 0) plus edge barriers. The old `Water` strip lay on the ground at road height. The ground ran to y -250 m, past the pier barrier, and after that there was nothing. So the car went over the 0.8 m barrier, crossed a blue surface it could not tell from road, then fell out of the world. The fix drops the sea below a quay wall instead of adding collision to the water, so falling in still reads as falling in.

The Water plugin has wave normal textures, but it is off in this project. Turning on an experimental plugin for one texture was not worth it, so the waves are analytic sine sums in the material (no texture, license-clean).

The Custom node's `Inputs` array only grows when the whole existing element is sent back with it (each element carries an `input` struct). Sending just `inputName` fails with "elements changed alongside the size change".

The PIE car can be moved with `ActorTools.set_actor_transform` on `UEDPIE_0_Graybox…BP_DS_SportsCar_C_0`. That made the sea and flip tests possible without driving. The editor started on VehicleBasic twice after a restart, so the tests loaded Graybox first.

## 2026-11-25 — Minimap and speed

The minimap reads the builder's `Roads` and `Boxes` every frame instead of baking a texture. That comes to about 20 lines, 10 quads and 5 rings, so it costs nothing to speak of, and it follows any layout change made through MCP. The bounds come from road ends and signal rings, so the empty sea and apron do not shrink the map. The map is north-up (rotated 180) and does not turn with the car, because a map that turns with the heading would spin during drifts.

At scale 1.5 the engine large font came out about as tall as the small font. The scale is now a config value, `SpeedTextScale` 3.

## 2026-11-25 — Dial and sonar

Both corners are drawn on the canvas, no UMG. Filled shapes go into persistent `FCanvasTriangleItem` lists that are reset each frame, so the triangle arrays stop allocating after warm-up; the arc, rings and clipped roads are canvas lines. Labels such as "KM/H" are static FStrings, because a `TEXT()` literal passed to `GetTextSize` builds a temporary FString every frame. The speed, the count and the sonar label are rebuilt only when their value changes. The sonar collects its geometry once, in `ADSHUD::BeginPlay`. In the first PIE look the empty arc track was almost as bright as the fill; `DialTrackAlpha` 0.35 was added after the screenshots. One `ds.Lock` missed because a 2 s `ds.Drive` had already carried the car out of the zone. Tests ended with `ds.ResetSignals`, so `Saved/SaveGames` is empty.

## 2026-11-30 — Skid marks

The first PIE run laid 144 strips that could not be seen. The dresser's Fab surface tiles sit above the collision top: roads 2 cm, pads 3.4 cm. Strips at contact + 1.5 cm were under them, so `MarkLiftCm` is now 5. They were still invisible, even with `M_DS_Neon` swapped in through MCP. Swapping the mesh to the engine Cube made them show at once, so the engine Plane was being seen from its culled side. The strips are now a cube 1 cm thick. With the real material the marks read as dark grey, because the wet road's specular still lifts them a little.

During this session the editor's main window dropped out of the SlateInspector tree and a "Memory Pressure Warning" came up. The console box was unreachable until the owner brought the window to the front.

## 2026-11-30 — Tire smoke

Several PIE shots showed no smoke even though the pool reported live puffs with fade near 1. Swapping in `M_DS_Neon` showed the quads only in the bottom-left corner. At drift speed the puffs, which kept 20% of the car's speed at first, fall behind the chase camera within a fraction of a second. Two changes were made while looking: the fade now goes through a VertexInterpolator (PerInstanceCustomData is reliable in the vertex shader), and the code was briefly run without the fade. The real answer came from holding the puffs for 30 s (`PuffLifeSeconds` in memory) and parking the car in front of them with `ds.Goto 1`: the puffs render. Inherit velocity went to 0.5 and the end size to 4 m so more of the cloud stays in view. The glow, raised to 0.6 for the test, settled at 0.2.

The scripted drift (`ds.Drive 1 0 0 3 1 1 1 1.0 0.6 D 0 2.5`) only reaches a drift from a fresh PIE start; after a respawn or a second run it rarely does. Assets still cannot be saved during PIE.

## 2026-12-01 — Sea readability

At night the waves in `M_DS_Water` only show where something bright reflects in them. The sky is near black and the moon sits over land (`MoonDirection` 0.91, 0.33, 0.26), so the sea stayed a flat dark band at any wave strength. Emissive terms were added instead.
- A first sheen at power 5 and strength 0.35 made a white stripe at the horizon from the hill.
- Power 8 at 0.12, with crests at 0.3, is the state handed to the owner.
- The main window dropped out of the SlateInspector tree twice while a "Message Log" window was open; the owner brought it back. A ProgrammaticToolset script that asks for a material expression that does not exist fails the whole script, even inside a Python `try`.

## 2026-12-01 — The apron over the sea

The sea work on 2026-11-25 read the map's boxes, `Outer apron` included (center y 750, size 3000), and still missed that it reached y −750, over the lowered sea. Every later sea test was looking at the apron's flat Skyline-material top, so neither wave strength nor emissive terms changed what showed near the pier. With the apron cut at the pier edge, the existing material reads as water. The emissive glints, crests and sheen from earlier today may now be too strong close up; the owner should judge.

## 2026-12-01 — Sea moiré

Once the apron no longer covered it, the sea showed the six-wave sum at full strength out to the horizon. The 0.75–1.9 m waves are smaller than a pixel past a few hundred meters, so they aliased into a screen-like pattern, and the crest and sheen terms made the whole surface silver. Each wave is now weighted by `saturate(1 - dist / (wavelength * 60 m))` in both the normal and the emissive node.

## 2026-11-30 — Checking the sea blink

The owner's video had five single-frame drops of 5–13 luma in the horizon band (rows 630–690) in 123 frames. After the roughness change, the same hill view (car at −150, 180, 29 m, yaw −90) was recorded at 30 fps with ffmpeg `gdigrab` on the editor window. Measured only over the part of the game the chat window did not cover, the band held at 50.26 in all 355 frames, with no single-frame drops, standing and with a scripted throttle; the car barely moved in the second run. With SSR on or off (`r.SSR.Quality 0`) the band was identical, so SSR no longer touches the sea. `gdigrab` with a window title captures whatever covers that screen area, so the first measurement was taken over the chat window and was invalid. The recordings were deleted because they contained the chat.

## 2026-12-02 — Fades, ending music, credits

The fade is drawn by the HUD, not a camera fade, because the title is a HUD overlay and the HUD already knows the menu mode. It watches the mode change from Title to Playing instead of adding a call in the controller. It runs on `UWorld::GetRealTimeSeconds` so it does not stall if the game is paused.

The credits lines use the `.` config prefix. With `+` an entry is only added when it is not already in the array, so repeated empty lines (the gaps) would have collapsed into one.

After the ending's Enter, the HUD opens the credits through the controller, which turns driving off. The same Enter press does not also close the credits: the menu context is added while Enter is down, and Enhanced Input's `FModifyContextOptions::bIgnoreAllPressedKeysUntilRelease` defaults to true. Not checked in PIE.

The "GAME" credit is the git user name; the owner may want a different name there.

## 2026-12-02 — Title stage

Menu text now goes through `FSlateFontInfo` on `FCanvasTextStringViewItem` instead of scaling the engine's small bitmap font, so a 104 px logo stays sharp and any UFont can be dropped in from the ini. Slate sizes are points at 96 DPI, so pixel sizes are multiplied by 0.75.

The controller re-applies the title view target each tick while the title is up, because possession resets the view to the car and BeginPlay order between the controller, the pawn, and the stage is not fixed. For the same reason the stage starts its static in its own BeginPlay when the controller has already activated it.

The first composition put the column 35 m away; the column mesh from `DA_SignalScan` is sized to be read from across the map, so it filled the middle of the screen. At 70 m, 4 m right of the camera line, it reads as a thin beam right of the text. The car at 13 m, 3.8 m right, yaw −8° relative to the stage, shows its rear three-quarter with the headlights toward the column.

After `ds.Play` the look-only column was still standing in front of the car, which would read as an unscanned signal, so it is now hidden outside the title.

A vertical canvas line at 0.67 px (1 px × the 1280-wide PIE scale) did not show in the capture while the diagonal did; the frame line has a 1.5 px floor.

## 2026-12-02 — Final screen

The ending moved from a HUD-only overlay polling `WasInputKeyJustPressed` into a controller menu mode, so it uses the same Enter action as the menus, turns driving off, and the corners and radio panel drop out on their own.

Canvas cannot blur the scene, and a Slate `SBackgroundBlur` on the viewport would also blur the HUD text, which is drawn into the viewport before Slate overlays. Depth of field through a post process component keeps the text sharp. The first PIE look showed no blur at all: `AHUD`'s constructor calls `SetHidden(true)`, and `UPostProcessComponent::GetProperties` reports enabled only when `ShouldRender()`, which is false on a hidden actor. `ADSHUD` now calls `SetHidden(false)`.

The first captures came out lighter and bluer than the reference at `EndingDarken` 0.62, so the ini sets 0.8. The bar glow reads as faint square frames rather than a soft glow; left as is for the owner to judge.

The Unreal editor showed a "Memory Pressure Warning" during this PIE session.

## 2026-12-02 — 5/5 screen polish

Canvas colors are linear and shown through the sRGB conversion, so (1, 0.36, 0.08) came out as a light peach; (1, 0.12, 0.01) is the vivid orange of the reference. The wave's glow passes were first scaled with the screen, which at the 1280-wide PIE window still read as a thick band; its thicknesses are now plain pixels.

In a single MCP script, several `ds.*` console lines run on consecutive frames. `ds.Enter` sent right after `ds.Lock` landed before the controller's Tick had opened the ending, so the screens were skipped; one command per call, with a capture between, steps through them.

The bash tool failed twice on heredocs holding this C++ (an "unexpected EOF while looking for matching quote" before anything ran); the edits went through Python script files in the scratchpad instead.

## 2026-12-02 — Voice-timed typing

Before, typing waited 2 s for the fade and then ran at 25 characters per second, about 8 s for the four lines, while the 8.9 s voice started at the lock, so the text trailed the voice by about 2 s at the start. The reveal is now a share of the voice's length, with pauses weighted on punctuation. The reverted 5/5 code is the `ff71d33` version of `DrawEndingSummary`.

## 2026-12-02 — Credits

The credits text moved into a data asset rather than an ini list: the owner wants to edit it later, and the names carry ğ, Ö, ü, which an ini without a BOM may not read as UTF-8. The C++ defaults spell them with `\u` escapes so the source stays ASCII. The asset was created through MCP `DataAssetTools.create` and saved; its defaults came from the class constructor.

The 5/5 screen had no minimum time, so the Enter that moved off the message, pressed twice, went straight on to the credits. The hold and grace times fix that without auto-advancing anything.

## 2026-12-02 — Underglow

At 40 unitless the light did not show at all; 3000 showed a white pool, because the blue clipped to white under the fixed exposure; 700 to 1100 keeps it blue. Through MCP `set_properties`, `LightColor` (an FColor) takes 0..1 floats in lowercase `r`, `g`, `b`, `a`; uppercase 0..255 keys were read as white. The Blueprint's inherited component is reachable as `Default__BP_DS_SportsCar_C.UnderglowLight`.

## 2026-12-02 — Livery by projection

The template body has no UV layout made for a wrap, and a Gemini image cannot follow one, so the masks are projected in local space instead. `SKM_SportsCar` is only a 4-vertex placeholder; the visible body is the static mesh `SM_SportsCar` on the Blueprint component `Chassis_Main` (slot 1 is the paint, slot 0 the chassis). Its local bounds are x −223..248, y ±114, z −2..121 cm. The Custom node's `Inputs` array was grown in two `set_properties` calls (first keeping the existing element, then renaming), as on 2026-11-25. Blue on black read faintly at night until `LiveryGlow` added it as emissive.

## 2026-12-03 — Night freight street

The first placement of the car in that street showed a wall: the capture came while the title-to-car camera blend was still running. A second capture a few seconds later was correct. The neon window at (1.6, 0.25, 4.0) read white; (0.55, 0.08, 1.5) keeps it purple. New rect and spot light actors default to lumens here: 600 lm (purple) and 2500 lm (dock) read right under the fixed exposure.

## 2026-12-03 — Art review 01, round 1

Each item was applied by a separate scene-builder run through MCP. `set_properties` on the builder stores values but does not run `OnConstruction`, so the editor view kept the old neon until the saved level was reloaded with `SceneTools.load_level` (`RerunConstructionScripts` is editor-only and not a UFUNCTION in 5.8). In PIE the builder rebuilds at BeginPlay anyway.

The bright walls do not come from the lamps: they stay evenly lit with no lamp-pool lights at all. Sky light 0.24, moon 0.32 lux and the fixed +1.9 exposure on light wall material do it. With the wet reflections gone the asphalt reads near black (about 4, 6, 12 in the capture). Both are left for an owner decision on exposure/ambient.

Spot lights in lumens get brighter when the cone narrows (`SpotLightComponent.cpp`), so the dock lamp dropped to 700 lm at 40°. The moon moved from yaw 200 (lit from the right, right building shadowed the street) to yaw 330; pitch −30 because at −35/−45 the left building's shadow stopped at the sidewalk. With cascaded shadows and PCF, `LightSourceAngle` does not soften edges; only PCSS (experimental) would, so it was left as is. The sky and water `MoonDirection` are plain vector parameters and were updated with it. The moon light is now 30 degrees up (the 2026-11-20 entry says 45).

The owner's PIE shot showed no pool under a lamp and a bright band about 10 m ahead of the car. The lamp pool code puts each spot light straight down, 0.3 m under the builder head (1.6 m out from the pole), so a pool cannot sit 10 m away. The band matches the headlights (1500 cd, aimed 4° down from about 0.7 m), which on wet asphalt reflected away and now show on the matte ground. At 110 cd the lamp gave a fraction of that, so it was raised to 350 cd.

The second owner shot showed lamp heads and pools disagreeing in every direction. `get_bounds` on `Street_Light_A_05`: x −4.6..90.3, y 357.9..373.8, z 0..307 cm. The arm runs along +X (so the saved yaw offset 90 was right; −90 was tried and reverted) and the pole stands at y ≈ 366, not at the pivot. Scaled ×2.44 to 7.5 m, that is about 8.9 m sideways along the road. The pole offset is a data value on the dressing asset, so another lamp mesh can set its own.

## 2026-12-05 — Cooked materials and the usage flag

Shipping writes no log, so the diagnosis needed a Development package. Stopping the game with a kill lost the buffered log tail once; `-FORCELOGFLUSH` keeps it. `FPackageName::DoesPackageExist` does check the IoDispatcher in a cooked game, so it was not the cause, but the cooked path now always tries the load and logs a miss. The glTF-imported Fab packs (Containers, Neon Signs, Vending Machine, Freight container) have no masters of their own: every material is an instance of the engine plugin material `M_GLTF`. Saving the flag on that would edit the engine install, so the packs now use the project copy `M_DS_GLTF` instead. Through MCP, `MaterialInstanceTools.set_parent` changes the parent in memory but does not mark the package dirty, so `save_assets` skipped it and the first Development check still logged all 14. `ObjectTools.set_properties` with `Parent` does mark it dirty. Saving 14 instances in one script deadlocked the editor (game thread idle inside `InternalPromptForCheckoutAndSave`, no dialog); one instance per call saved fine.
