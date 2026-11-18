# Editor steps — Signal Lock (M2)

The C++ is already compiled. Do not reimport or edit the existing car, tuning asset, or `VehicleBasic` until the steps below. No Blueprint parent change is required.

## 1. Open the project

Open `DriftSignal.uproject`. The drift line should start with **DS v11**. That is the build that includes Signal Lock.

## 2. Create the signal data asset

1. In the Content Browser, open `Content/DriftSignal`.
2. Right-click → Miscellaneous → Data Asset.
3. Pick `DSSignalData`. Name it `DA_Signal_Test`.
4. Open it and set:
   - Signal Id: `Test01`
   - Display Name: `Test Signal`
   - Required Band: `Mid`
   - Lock Seconds: `2`
   - Wrong Band Rate: `0.4`
   - Clarity Decay Per Second: `0.1`
   - Spin Penalty: `0.25`
   - Reset On Spin: leave it. The running code ignores it and subtracts Spin Penalty once instead.
   - Is Last Transmission: unchecked
5. Sounds, for this test only (short editor beeps, not a radio loop):
   - Static Sound: `/Engine/EditorSounds/Notifications/CompileFailed_Cue`
   - Clear Sound: `/Engine/EditorSounds/Notifications/CompileSuccess_Cue`

   In the picker, enable "Show Engine Content", then search `CompileFailed_Cue` and `CompileSuccess_Cue`.
6. Save the asset.

## 3. Place the zone

1. Open `Content/VehicleTemplate/Maps/VehicleBasic`.
2. Place an actor: Place Actors → search `DSSignalZone` (the C++ class). A Blueprint child is optional; the C++ actor is enough.
3. Put it on a stretch of road you can drift, a bit above the ground so the sphere covers the car.
4. On the instance, assign `DA_Signal_Test` to Signal Data. Leave Radius at `2000` (20 m) unless the car never enters it.
5. Save the map.

## 4. Play

1. Play in the editor with the keyboard car.
2. Drive into the sphere. A green line should read `DS v11 SIGNAL Test Signal need MID clarity 0%`.
3. Hold any drift. The required MID band fills clarity in about 2 seconds. Another band fills at 40 percent of that pace. Letting the drift go should drop clarity slowly, about 10 percent per second. A spin should take off about 25 percent once, not clear the bar.
4. At 100% the line stays at 100%, `OnSignalLocked` fires, and the clear beep plays. Leaving and re-entering should still say 100%. The lock is also written to `Saved/SaveGames/DriftSignalSignals.sav`.
5. To try the lock again, stop play, delete that `.sav`, and play once more.

If `DA_Signal_Test` was saved earlier, open it and set Lock Seconds to `2` and Clarity Decay Per Second to `0.1`, then save. Those two fields keep the old saved numbers until you do. Wrong Band Rate and Spin Penalty already apply at `0.4` and `0.25`.

The CSV from that session (`Saved/Telemetry/drift_<timestamp>.csv`) should gain `signal_id` and `clarity` columns. Inside the zone, `signal_id` is `Test01`.
