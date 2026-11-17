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

### Not done

- Project has not been built or played from this session. Compile and "template car drives" are waiting on an editor or command-line build by the owner.
- No gameplay classes beyond the template. Next milestone is M1 (`ADSVehiclePawn`, `UDSVehicleTuning`), only after the template car is confirmed driving.
