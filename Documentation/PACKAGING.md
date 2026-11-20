# Packaging DRIFT//SIGNAL (Windows)

`Tools/package_win64.bat` asks Unreal Automation Tool to compile a Win64 Shipping game, cook the Graybox map and the assets it references, stage a pak, and copy the result to `D:\DriftSignal_Build`.

This script was written and not run. There is no measured size or duration yet.

## Before you run it

- The third-party Fab packs are not in git. Package on the machine that has them (see "Setting up the project on a new computer" in `ASSET_REGISTRY.md`), or the build ships the plain graybox.

1. Save the district as `Content/DriftSignal/Graybox` (see `M3_GRAYBOX.md`). The script also accepts `Content/DriftSignal/Maps/Graybox` if that file is the one on disk. It cooks whichever of those two exists, and prefers `Content/DriftSignal/Graybox` when both exist.
2. Close the Unreal editor. The cook launches `UnrealEditor-Cmd`, and a second editor on this machine will fight it for memory.
3. Confirm `D:\UE_5.8\Engine\Build\BatchFiles\RunUAT.bat` is the 5.8 install.

The editor startup map in `Config/DefaultEngine.ini` stays `VehicleBasic`. The script overrides the packaged default with the Graybox path it selected, so the gift build opens the district. `-map` is the only map passed to the cook, so VehicleBasic, the offroad level, and the time-trial level are not cooked.

## How to run

From a command prompt:

```bat
D:\DriftSignal\Tools\package_win64.bat
```

Flags, matching `ProjectParams.cs` in this engine: `-platform=Win64`, `-clientconfig=Shipping`, `-build`, `-cook`, `-stage`, `-pak`, `-archive`, `-archivedirectory=D:\DriftSignal_Build`, `-prereqs`, `-noP4`, `-unattended`.

A finished run prints the archive path in the UAT log. The game executable is under the Windows folder inside `D:\DriftSignal_Build`, named from the project (`DriftSignal`).

## Time and size

Not measured. On this laptop, a first Shipping cook of one small map plus the vehicle Blueprint it references is likely on the order of half an hour to a couple of hours, and the archive is likely a few gigabytes. Later runs reuse cooked data and are shorter. Treat those figures as a planning guess until the script has been run once.

## Giving the build to someone

1. Zip the Windows folder that UAT archived (the folder that contains `DriftSignal.exe` and the `Engine` content next to it). Do not send `Source`, `Saved`, or the `.uproject`.
2. `-prereqs` stages the Visual C++ installer beside the game. If the other machine has never run an Unreal game, they should run that installer first.
3. They unzip the folder and start `DriftSignal.exe`. No Epic Launcher and no Unreal install are required.
4. Shipping builds do not register `ds.Goto`, `ds.ResetSignals`, `ds.UnlockAll`, or `ds.Respawn`.
