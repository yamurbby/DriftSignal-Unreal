# DRIFT//SIGNAL — Unreal Engine prototype

*Every turn leaves a signal.*

This repository is the **Unreal Engine 5.8 + C++ prototype** of DRIFT//SIGNAL, a small night-time drift game. Hidden radio transmissions sit around a harbour district. Near one, the radio plays static and the HUD shows a target drift band. Holding a clean drift inside that band raises Clarity. At 100% the signal locks: a voice or music fragment plays, and a new layer joins the music. There is no points score.

![Main menu](Documentation/screenshots/menu.webp)

| Tuning into a signal | Harbour overpass | Lookout |
|:---:|:---:|:---:|
| ![Concrete Echo signal with the Shallow / Mid / Deep drift bands](Documentation/screenshots/liman.webp) | ![Driving under the harbour overpass toward First Contact](Documentation/screenshots/first-contact.webp) | ![Lookout area, signal too weak to lock](Documentation/screenshots/lookout.webp) |

## Project status

This is a finished prototype, kept as an archive. It is not under active development.

## What is in here

- `Source/DriftSignal/`: C++ gameplay code. It covers drift detection and drift assist on top of Chaos Vehicles, Signal Lock zones and clarity math, the procedural radio, the adaptive music director, the canvas HUD and menus, and a runtime graybox district builder.
- `Content/DriftSignal/`: project assets such as data assets, materials, maps, and UI fonts (Git LFS).
- `RawAudio/`: source audio for music stems and voice fragments (Git LFS).
- `Documentation/`: concept review, roadmap, technical architecture, test plans, asset registry, changelog, and development log.

## Third-party assets are not included

The Fab and Quixel Megascans packs used for set dressing (surfaces, guardrails, bollards, industrial props, puddle decals, and others) are **not in this repository**, because their licenses do not allow redistribution. `Documentation/ASSET_REGISTRY.md` lists each one with its source and license.

Without them **the project will not open in its full form**. It builds, and the district falls back to plain graybox meshes where a pack asset is missing. The intended art and a packaged build both need those packs installed locally from Fab. The imported audio in `Content/DriftSignal/Audio/` is also not tracked. Import it from `RawAudio/` in the editor.

## Building

- Unreal Engine 5.8 (Epic Games Launcher build)
- Visual Studio 2022 (17.14+) or 2026 with the "Game development with C++" workload
- Git LFS (`git lfs install` before cloning)

```
<UE_5.8>\Engine\Build\BatchFiles\Build.bat DriftSignalEditor Win64 Development "-Project=<path>\DriftSignal.uproject" -WaitMutex
```

Then open `DriftSignal.uproject`. Controls are keyboard only.
