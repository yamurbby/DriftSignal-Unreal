# M3 editor checklist

Do this in the DriftSignal editor after the latest DLL is loaded. Nothing in this list was confirmed from a coding session. Tick each item only after you see the expected result.

Clarity tests (`DriftSignal.Clarity.*`) were run earlier and are not part of this pass. `DriftSignal.Signals.*` compiled on 2026-11-18 and has not been run. Skip `UnrealEditor-Cmd` unless you choose to run those later.

## Graybox

1. Create an Empty Level (not Empty Open World). Save it as `Content/DriftSignal/Graybox` (or `Content/DriftSignal/Maps/Graybox` if that file is already the district).
   Expected: the level opens and saves. World Partition is off.

2. Add a Directional Light, Sky Atmosphere, Sky Light, and Exponential Height Fog. Place `ADSGrayboxBuilder` at `(0, 0, 0)`. Place a Player Start at `(0, 0, 100)` cm. Set the World Settings game mode override to `BP_VehicleAdvGameMode`.
   Expected: the First Contact pad, port loop with the Harbor pad, warehouse street ending in the Concrete Echo pad, pier, and hill with its hairpin pads appear. Five text labels sit on the signals: First Contact, Harbor Static, Concrete Echo, Switchback, LAST TRANSMISSION. Moving the builder moves the roads and, on the next play, the radios.

3. Play.
   Expected: the title is over a live world. The car does not steer. You do not hear the radio yet.

## Each signal

4. Choose TUNE IN.
   Expected: the title goes away, the radio HUD appears, and the gear/MPH widget does not. The car sits just outside an orange ring, facing First Contact. A dimmer ring sits at half the radius. The beacon is on the far edge of the ring, not in the camera. The HUD asks for DEEP. The top right reads `FREQUENCIES 0/5`. Driving into the ring starts the hiss.

5. Hold a drift inside First Contact until clarity reaches 100%.
   Expected: a short rising chirp, the beacon turns blue and stays blue, and the HUD says SIGNAL LOCKED. `FREQUENCIES` becomes `1/5`.

6. Drive to Harbor Static on the pad inside the port loop `(182, 40)` m, band MID, then Concrete Echo on the pad at the end of the warehouse street `(195, -110)` m, band SHALLOW, then Switchback on the flat landing `(5, 150)` m at 19.2 m height, band DEEP. Lock each one.
   Expected: each unlocked beacon is orange and hisses when you are near. A wrong band still raises clarity, slower than the asked band. Letting go of the drift drops clarity slowly instead of wiping it. After each lock the counter climbs. Beacons you already locked stay blue.

7. Drive to LAST TRANSMISSION on the summit `(-260, 180)` m, about 31 m up, before the other four are locked.
   Expected: the HUD draws SIGNAL TOO WEAK on the beacon. Clarity does not rise. The beacon stays orange.

8. Lock the remaining district signals, then drift the summit in MID.
   Expected: this one now gains clarity and locks. The screen fades toward black over about 2 seconds and types `LAST TRANSMISSION — message goes here`. Enter does nothing until the fade and the text finish. Enter then returns you to the car. The counter reads `5/5`.

9. Stop play and play again.
   Expected: the five beacons load blue from the save. The ending does not replay by itself. The title still comes up first, with no radio under it.

## Menus

10. From the title, press Up and Down, then Enter on FREQUENCIES.
    Expected: the selection moves. FREQUENCIES lists the locked names and `5/5`. BACK returns to the title. Escape on the title does nothing.

11. TUNE IN, then press Escape.
    Expected: the world pauses. RESUME, GRAPHICS, RESET SIGNALS, QUIT TO TITLE, and QUIT are listed. The radio is silent.

12. Open GRAPHICS and choose Medium, then stop and play again.
    Expected: the first run on this machine had applied Low. Medium stays selected and marked current. High does the same. The choice is still there after a restart.

13. RESET SIGNALS.
    Expected: the cursor starts on NO. YES clears the save, turns every beacon orange, and the frequency list is empty. NO leaves the locks alone.

14. QUIT TO TITLE, then QUIT.
    Expected: QUIT TO TITLE shows the title and the car does not drive. QUIT closes the game.

## Dev commands

Open the console during a Development play session (tilde). These names are absent from a Shipping build.

15. `ds.Goto 1`, then `ds.Goto 5`.
    Expected: the car appears at that signal, stopped, upright. `1` is First Contact and `5` is LAST TRANSMISSION when the graybox spawned them in order. A number past the count prints a warning and does not move the car.

16. `ds.UnlockAll`.
    Expected: the four district beacons turn blue and save. LAST TRANSMISSION stays orange. The ending does not start.

17. Lock the summit, then `ds.ResetSignals`.
    Expected: the save is gone, every beacon is orange, and the radio is silent if you are paused when you run it.

18. Drive onto the hill, flip the car, and run `ds.Respawn`.
    Expected: the car sits upright about 1.2 m above the nearest road, pointing along that road, with no leftover spin. With no graybox in the level, the same command uses the first Player Start.

## Packaging

19. Save the Graybox level, close the editor, and run `D:\DriftSignal\Tools\package_win64.bat`.
    Expected: UAT finishes and writes a Windows folder under `D:\DriftSignal_Build`. The game starts in the district. `ds.Goto` is not available. If the map was never saved, the script fails and that is the expected failure.
