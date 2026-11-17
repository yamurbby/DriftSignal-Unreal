# Editor steps — Signal Lock (M2)

The C++ is already compiled. Do not reimport or edit the existing car, tuning asset, or `VehicleBasic` until the steps below. No Blueprint parent change is required.

## 1. Open the project

Open `DriftSignal.uproject`. The drift line should start with **DS v8**. That is the build that includes Signal Lock.

## 2. Create the signal data asset

1. In the Content Browser, open `Content/DriftSignal`.
2. Right-click → Miscellaneous → Data Asset.
3. Pick `DSSignalData`. Name it `DA_Signal_Test`.
4. Open it and set:
   - Signal Id: `Test01`
   - Display Name: `Test Signal`
   - Required Band: `Mid`
   - Lock Seconds: `3`
   - Clarity Decay Per Second: `0.5`
   - Reset On Spin: checked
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
2. Drive into the sphere. A green line should read `DS v8 SIGNAL Test Signal need MID clarity 0%`.
3. Hold a drift in the MID band (about 22–40°) with throttle down. Clarity should climb and hit 100% in about 3 seconds of correct-band drift.
4. At 100% the line stays at 100%, `OnSignalLocked` fires, and the clear beep plays. Leaving and re-entering should still say 100%. The lock is also written to `Saved/SaveGames/DriftSignalSignals.sav`.
5. To try the lock again, stop play, delete that `.sav`, and play once more.

Wrong band, or no drift, should lower clarity. A spin should drop it to 0.

The CSV from that session (`Saved/Telemetry/drift_<timestamp>.csv`) should gain `signal_id` and `clarity` columns. Inside the zone, `signal_id` is `Test01`.
