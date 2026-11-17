# Changelog

## 2026-11-17 — M0 foundation

- Reviewed the Vehicle template project, `.gitignore`, and Git LFS attributes. No ignore/LFS edits; both already match the UE 5.8 rules in `CLAUDE.md`.
- Initialized Git and Git LFS and made the first commit of the template project plus these docs.
- Added `TECHNICAL_ARCHITECTURE.md`, this changelog, `DEVELOPMENT_LOG.md`, and an empty `ASSET_REGISTRY.md`.
- Owner confirmed in the editor: the project compiled with no errors, and the template sports car drives in `VehicleBasic`. M0 accepted.

## 2026-11-17 — M1 start: tuning asset and steering ramp

- Added `UDSVehicleTuning` and `ADSVehiclePawn` (subclass of `ADriftSignalSportsCar`, so the sports-car constructor stays on the parent chain).
- With a tuning asset assigned, steering and handbrake input rates, and handbrake torque scale, come from that asset. Drift bands and assist strength are stored only.
- Command-line builds of `DriftSignalEditor` Win64 Development succeeded.
- Owner wired `BP_DS_SportsCar`, `DA_Tuning_Default`, and the default pawn. The car drives, and editing Steering Ramp Up Speed changes steering without a recompile.

## 2026-11-17 — M1 drift detection

- Added `UDSDriftComponent` on `ADSVehiclePawn`. Each tick it stores signed slip angle, horizontal speed, `bIsDrifting`, and band `None` / `SHALLOW` / `MID` / `DEEP`.
- Enter and exit speed and angle, plus band hysteresis, come from `UDSVehicleTuning`. Delegates fire on drift start, drift end, and band change.
- Temporary on-screen text is on by default. `ds.DriftDebug 0` hides it. No assist and no score.
- Command-line build of `DriftSignalEditor` Win64 Development succeeded (45 seconds). Not driven yet in this session.
- Reverse gear and velocity behind the nose no longer count as a drift. Absolute slip above `DriftSpinAngleDegrees` (90) shows SPIN with band None. Debug text says OVER when the angle is past the deep band.
- A normal editor link was blocked because Live Coding was active. `Build.bat` with `-LiveCoding` then compiled successfully (44 seconds, no link step in the log). The editor kept the previous DLL, so reverse still showed DRIFT.
- Debug readout now starts with build tag `v3`. Normal full link of `DriftSignalEditor` Win64 Development, without `-LiveCoding`, succeeded in 31 seconds and linked `UnrealEditor-DriftSignal.dll`.
- Owner confirmed `v3` is running: reverse shows SPIN, and driving straight shows grip.

## 2026-11-17 — M1 drift assist v1

- Added `UDSDriftAssistComponent`. While `bIsDrifting` and the slip is past `DriftAssistTargetAngleDegrees`, it applies yaw damping and counter-steer through `UPrimitiveComponent::AddTorqueInRadians` (`bAccelChange` true), scaled by `DriftAssistStrength`. It does not add slip.
- Assist debug line is `DS assist v1`. The drift line stays `v3`.
- First compile failed: `VehicleState` is protected. After removing that read, a normal full link succeeded (`Result: Succeeded`, 6 seconds) and linked `UnrealEditor-DriftSignal.dll`. Not driven yet.

## 2026-11-17 — Drift telemetry

- While playing, `ds.Telemetry` (default 1) writes `Saved/Telemetry/drift_<timestamp>.csv` at 20 rows per second and flushes when play ends.
- The yellow assist line is gone. A session summary stays on screen: drifts started, clean returns to grip, spins that ended a drift, longest drift, max absolute slip. Debug tag is `v4`.
- Normal full link of `DriftSignalEditor` Win64 Development succeeded (`Result: Succeeded`, 8 seconds) and linked `UnrealEditor-DriftSignal.dll`. Not driven yet.

## 2026-11-17 — Handbrake initiation (v5)

- A 2-minute telemetry pass showed the handbrake slowing the car in a straight line (slip about 3°) and assist never starting because slip stayed under the 32° target. Stopped, slip jumped to ±180 and showed SPIN.
- While the handbrake is held above 30 km/h, rear wheels (`EAxleType::Rear`) get `SetWheelFrictionMultiplier` scaled by `HandbrakeRearGripMultiplier` (0.2), restored over `HandbrakeGripRecoverySeconds` (0.35). A steer-direction yaw kick uses `HandbrakeYawKick` (1.5 rad/s²).
- `SetWheelSlipGraphMultiplier` is called with the same scale. `WheelSystem.cpp` multiplies lateral force by `LateralSlipGraphMultiplier` only when the slip graph is not empty. These sports wheels leave `LateralSlipGraph` empty, so the call that changes their lateral limit is `SetWheelFrictionMultiplier` (`FrictionMultiplier` on the grip circle).
- Assist target default is 18°. Below `DriftLowSpeedGripKmh` (5) slip is 0 and the state is grip. Debug tag is `v5`.
- Normal full link of `DriftSignalEditor` Win64 Development succeeded (`Result: Succeeded`, 66 seconds) and linked `UnrealEditor-DriftSignal.dll`. Not driven yet.
