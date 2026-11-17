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
