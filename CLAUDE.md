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

Design docs: `Documentation/` (CONCEPT_REVIEW.md, ROADMAP.md, later GDD.md, TECHNICAL_ARCHITECTURE.md, ASSET_REGISTRY.md, CHANGELOG.md, DEVELOPMENT_LOG.md).

## Scope rules (do not expand without the owner's OK)
In: one RWD car, one compact district (port/industrial loop + hillside road), drift assist, Signal Lock, 4–5 signals, adaptive music stems, waveform HUD, minimal menu, Windows packaging.
Out (for now): garage, customization, multiple cars, highway, replay, PCG, World Partition, multiplayer, characters/mocap, points/combo scoring.

## Keyboard design constraints
- Inputs are digital. Signal Lock uses **3 wide drift-angle bands**: SHALLOW / MID / DEEP (exact degree ranges live in a data asset, not code).
- Steering needs input smoothing/ramping; drift assist is ON by default.

## Architecture rules
- C++ for reusable gameplay logic and anything per-tick (drift detection, assist, clarity). Blueprints for configuration, level wiring, UI layout, VFX/audio hookup.
- Tuning is **data-driven** (UDataAsset / UPrimaryDataAsset). No magic numbers buried in .cpp files. No giant god class.
- Prefer small `UActorComponent`s on the vehicle pawn over one huge pawn class.
- Base vehicle: Chaos Vehicles (`ChaosVehicles` plugin/module). Extend the template's wheeled vehicle pawn rather than rewriting physics.
- Planned C++ classes (create only when the milestone needs them):
  - `ADSVehiclePawn` — subclass of the Chaos wheeled vehicle pawn; owns components, binds Enhanced Input.
  - `UDSVehicleTuning` — data asset: assist strength, steering ramp, handbrake behavior, drift band ranges.
  - `UDSDriftComponent` — computes drift state each tick (slip angle, speed, is-drifting, current band) and broadcasts delegates.
  - `UDSDriftAssistComponent` — applies assist (e.g., counter-steer help, yaw damping) based on tuning.
  - `ADSSignalZone` — actor with a volume, required band, lock duration, audio assets; owns Clarity logic.
  - `UDSSignalSubsystem` (world subsystem) — tracks locked signals, music layers, save of "signals found".
- Prefix: `DS` for all project C++ types.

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

## Assets & licensing
- Every external asset goes in `Documentation/ASSET_REGISTRY.md`: name, source URL, author, license, format, prep status, import status.
- Real car brands: logos/badges removed before any public build.
- The gift build's final transmission is a personal message; the public build uses a neutral ending. Keep it swappable via data asset.
