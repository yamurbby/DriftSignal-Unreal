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
