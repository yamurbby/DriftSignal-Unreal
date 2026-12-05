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

## 2026-11-17 — Drift sustain (v6)

- Handbrake grip cut and yaw kick last `HandbrakeDriftWindowSeconds` (0.4) after the press. After that window, while the car is still drifting, `SetWheelHandbrakeTorque` is 0 so a held key does not keep locking the rear wheels. Releasing the drift, or leaving the drift, restores `MaxHandBrakeTorque * HandbrakeStrength`.
- While drifting, speed lost since the retained ceiling is pushed back along the horizontal velocity with `AddForce` (`bAccelChange` true). The fraction is throttle × `DriftAssistStrength` × `DriftSpeedRetention` (1.5), clamped to 1.
- CSV gains `drift_id`. Each drift writes one `LogDriftSignal` line: duration, entry speed, exit speed, max slip, end state. Debug tag is `v6`.
- Normal full link of `DriftSignalEditor` Win64 Development succeeded (`Result: Succeeded`, 51 seconds) and linked `UnrealEditor-DriftSignal.dll`. Not driven yet.

## 2026-11-17 — Drift angle controller (v7)

- While drifting with throttle above 0.5, rear grip stays at `DriftRearGripMultiplier` (0.6). The handbrake window still cuts it further for 0.4 s to start the slide. Speed retention is unchanged.
- Steering into the slide targets 50°, no steer targets 30°, counter-steer targets 15°. The target blends at `TargetBlendSpeed`. A PD yaw torque drives slip toward that signed target through `AddTorqueInRadians` and does not aim at 0 while sustaining.
- Throttle below 0.5 for 0.3 s, or counter-steer for 0.6 s, ramps rear grip back over 0.4 s and blends the target to 0. Absolute slip above 80° applies the full max yaw acceleration toward center.
- CSV adds `target_deg`. Debug tag is `v7`.
- Normal full link of `DriftSignalEditor` Win64 Development succeeded (`Result: Succeeded`, 43 seconds) and linked `UnrealEditor-DriftSignal.dll`. Not driven yet.
- Owner tested `v7`: median drift 2.4 s (was 0.6 s), longest 4.2 s, 10 drifts, 1 spin.

## 2026-11-18 — Telemetry analyzer

- Added `Tools/analyze_telemetry.py` (Python 3, stdlib only). It prints each drift, session totals, and handbrake/throttle habits. `|slip|` below 5 km/h is ignored.
- Ran it on all six `Saved/Telemetry` CSVs. Exit code 0. No editor build; the script is not part of the Unreal module.

## 2026-11-18 — Signal Lock core

- `UDSSignalData` holds the signal id, required band, lock time, decay, spin reset, and the two sounds.
- `FDSClarityMath::Step` is a pure function: correct band adds `dt/LockSeconds`, a wrong-band drift decays at half rate, otherwise clarity decays, and a spin resets to 0 when asked. Result stays in 0..1.
- `ADSSignalZone` is a sphere trigger. While `ADSVehiclePawn` overlaps it, clarity steps from that pawn's drift component. At 1 it stays locked, stops the static, plays the clear sound, and broadcasts `OnSignalLocked`.
- `UDSSignalSubsystem` registers zones, remembers locked ids, broadcasts when any or all are locked, and saves them with `UDSSignalSaveGame`.
- Inside a zone the debug line is `DS v8 SIGNAL`. Telemetry gains `signal_id` and `clarity`. Drift tag is `v8`. Assist tuning is unchanged.
- Normal full link of `DriftSignalEditor` Win64 Development succeeded (`Result: Succeeded`, 73 seconds) and linked `UnrealEditor-DriftSignal.dll`. Not driven in the editor.

## 2026-11-18 — Clarity tests

- Four automation tests in `DriftSignal.Clarity`: correct band reaches 1, wrong band decays, spin resets, values stay in 0..1.
- Headless `UnrealEditor-Cmd` with `-nullrhi -unattended -ExecCmds="Automation RunTests DriftSignal; Quit"` reported `Result={Success}` for all four and `TEST COMPLETE. EXIT CODE: 0`. Process exit code 0.
- A missing save slot logged an error on that run. `LoadGameFromSlot` now runs only after `DoesSaveGameExist`. Relink succeeded (`Result: Succeeded`, 24 seconds). Tests were not re-run after that guard.

## 2026-11-18 — Signal Lock editor steps

- `Documentation/EDITOR_STEPS_M2.md` is the click-path for `DA_Signal_Test`, an `ADSSignalZone` in `VehicleBasic`, and the two engine editor sounds. No assets were created from here.

## 2026-11-18 — Radio HUD

- `ADSHUD` draws the radio panel in `DrawHUD` with `UEngine::GetSmallFont`. No widget asset.
- `BP_VehicleAdvGameMode` parents `ADriftSignalGameMode` and does not serialize a HUD class, so `HUDClass = ADSHUD` in that constructor is enough. The player controller also calls `ClientSetHUD`. No editor step.
- `ds.HUD` defaults to 1. While it is 1, the cyan line and the session summary stay hidden unless `ds.DriftDebug` is 1. Debug tag is `v9`.
- First link failed: `UCanvas` was incomplete in `DSHUD.cpp`. After including `Engine/Canvas.h`, the link succeeded (`Result: Succeeded`, 6 seconds) and linked `UnrealEditor-DriftSignal.dll`.
- Headless `Automation RunTests DriftSignal.Clarity` reported `Result={Success}` for all four tests and `TEST COMPLETE. EXIT CODE: 0`. The panel was not looked at in the editor.

## 2026-11-18 — Keyboard drift sustain (v10)

- A held handbrake stays armed until speed reaches `HandbrakeDriftMinSpeedKmh` (C++ default 25). Any steer starts the kick that way. With steer at 0, the kick uses the yaw rate when it is at least `HandbrakeYawKickDeadzone` (0.2 rad/s).
- Sustain holds while throttle is above `DriftSustainThrottle` or the handbrake is down. A held handbrake writes zero handbrake torque for the whole drift. Exit waits until both inputs are released for `InputReleaseExitSeconds` (0.4 s), counter-steer is held for 0.6 s, or speed drops under the exit speed.
- The HUD draws `DRIFT` plus the angle in blue, `SPIN` in orange, and nothing in grip, with a short flash when a drift starts.
- Telemetry adds `pos_x` and `pos_y` in meters. Debug tag is `v10`.
- Normal full link succeeded (`Result: Succeeded`, 56.63 seconds) and linked `UnrealEditor-DriftSignal.dll` at 1:10 PM. Not playtested in that session.

## 2026-11-18 — Forgiving signal lock (v11)

- While a drift is active, speed retention uses `max(throttle, handbrake)` so a held handbrake keeps the car from falling out of the drift when the throttle is up.
- Any drift adds clarity. The required band adds at `dt/LockSeconds`. Any other band adds that rate times `WrongBandRate` (default 0.4). A drift does not decay. Out of a drift, clarity falls at `ClarityDecayPerSecond` (default 0.1/s). A new spin subtracts `SpinPenalty` (default 0.25) once. `LockSeconds` default is 2.0. `bResetOnSpin` is unused so a saved asset still loads.
- Below `SpinReportMinSpeedKmh` (default 10) the state is grip, never SPIN. Debug tag is `v11`.
- Normal full link succeeded (`Result: Succeeded`, 51.70 seconds) and linked `UnrealEditor-DriftSignal.dll`.
- Headless `Automation RunTests DriftSignal.Clarity` found 4 tests. `Result={Success}` for Clamps, CorrectBand, SpinPenalty, and WrongBand. `TEST COMPLETE. EXIT CODE: 0`. Process exit code 0.

## 2026-11-18 — Test signal asset

- `Content/DriftSignal/DA_Signal_Test.uasset` and the `ADSSignalZone` placed in `VehicleBasic` (external actor) are now in the repo. No code change.

## 2026-11-18 — M3 graybox geometry

- `ADSGrayboxBuilder` builds the district in `OnConstruction` and again in `BeginPlay` from editable box, road, and yard arrays. Meshes are instances of `/Engine/BasicShapes/Cube`. Water has no collision. Other parts block.
- Roads are rotated cubes. The hill uses four slopes with 0.8 m rails. Container rows come from one yard recipe (12 x 2.5 x 2.6 m, alleys 6 m, stacks 1–3).
- A plain `Build.bat` stopped because the other open editor holds the Live Coding mutex on `UnrealEditor.exe`. The same target with `-NoHotReloadFromIDE` (not `-LiveCoding`) linked: `Result: Succeeded`, 53.20 seconds, `[3/5] Link [x64] UnrealEditor-DriftSignal.dll`. Not opened in the editor.

## 2026-11-18 — Graybox signal spots

- `Signals` on the builder lists name, location, radius, band, lock time, and last-transmission. Defaults are First Contact, Harbor Static, Concrete Echo, Switchback, and LAST TRANSMISSION.
- `BeginPlay` spawns `ADSSignalZone` actors with a transient `UDSSignalData`. Sounds stay null. The zone already skips `Play` when a sound is null.
- Each spot gets a transient `UTextRenderComponent` label in the editor, using `/Engine/EngineFonts/Roboto`.
- Link with `-NoHotReloadFromIDE`: `Result: Succeeded`, 25.34 seconds, `[3/5] Link [x64] UnrealEditor-DriftSignal.dll`. Not played.

## 2026-11-18 — Graybox editor notes

- `Documentation/M3_GRAYBOX.md` is the top-down sketch, the empty-level click path, and which builder arrays to edit. No code and no new compile.

## 2026-11-18 — Procedural radio

- A zone with no `StaticSound` and no `ClearSound` plays `UDSProceduralRadio`: mono 22050 Hz, queued as 16-bit PCM through `USoundWaveProcedural::QueueAudio`. Clarity crossfades filtered noise into a 440–660 Hz tone. A lock plays a short rising chirp. Volume falls off with distance from the zone. Assigned sounds keep the old path.
- `Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 58.38 seconds, `[4/6] Link [x64] UnrealEditor-DriftSignal.dll`. Not heard in the editor.

## 2026-11-18 — Signal beacons

- Each `ADSSignalZone` gets a 1 x 1 x 60 m cube with no collision and one point light at the base. Unlocked is signal orange. Locked stays electric blue.
- The cube uses a dynamic instance of `/Engine/EngineMaterials/EmissiveMeshMaterial` (unlit, parameter `Color`). The same color is sent to `SetLightColor`. The light does not cast shadows.
- `Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 48.34 seconds, `[3/5] Link [x64] UnrealEditor-DriftSignal.dll`. Not seen in the editor.

## 2026-11-18 — Frequencies and the last transmission

- The HUD draws `FREQUENCIES n/n` at the top right from the signal subsystem's registered zones.
- `TransmissionText` is on `UDSSignalData` and on each graybox signal. The summit default is `LAST TRANSMISSION — message goes here`.
- That signal does not gain clarity until the other registered signals are locked. While you are near it early, the HUD draws `SIGNAL TOO WEAK` on the beacon.
- When it locks, the HUD fades to near-black over 2 seconds and types the text at about 25 characters per second. Enter closes it after the fade and the text are finished.
- The first link failed: `DrawText` is non-const (`error C2662`). After removing `const` from those HUD methods, `Build.bat -NoHotReloadFromIDE` reported `Result: Succeeded`, 15.71 seconds, `[3/5] Link [x64] UnrealEditor-DriftSignal.dll`. Not played.

## 2026-11-18 — Title and pause overlay

- Play starts on a title drawn by `ADSHUD` over the live world: `DRIFT//SIGNAL`, the tagline, `TUNE IN`, `FREQUENCIES`, and `QUIT`. Arrow keys and Enter move the selection. The car's mapping contexts are removed until `TUNE IN`.
- Escape pauses with `SetPause`. The pause list is `RESUME`, `GRAPHICS`, `RESET SIGNALS`, `QUIT TO TITLE`, and `QUIT`. Graphics is Low / Medium / High through `UGameUserSettings::SetOverallScalabilityLevel` (0 / 1 / 2), applied and saved. The first run with no `bGraphicsChosen` flag forces Low.
- Reset asks YES / NO (NO is selected first) and then calls `ResetAllSignals`, which deletes the save slot and turns beacons orange. No widget assets.
- First link: `Result: Succeeded`, 106.39 seconds, `[6/8] Link [x64] UnrealEditor-DriftSignal.dll`. A follow-up so a cleared ending can play again: `Result: Succeeded`, 10.04 seconds, `[2/4] Link [x64] UnrealEditor-DriftSignal.dll`. Not played.

## 2026-11-18 — Dev console commands

- Editor and development builds register `ds.Goto`, `ds.ResetSignals`, `ds.UnlockAll`, and `ds.Respawn`. Shipping does not. UHT rejects `UFUNCTION(Exec)` inside `#if`, so the names are `FAutoConsoleCommandWithWorldAndArgs` entries.
- `ds.Goto N` teleports the possessed car to registered signal N (1-based) and zeroes linear and angular velocity. `ds.ResetSignals` clears the save and turns beacons orange. `ds.UnlockAll` locks every signal except a last transmission and does not start the ending. `ds.Respawn` stands the car on the nearest graybox road, or at the first player start.
- UHT failed once because those functions sat inside `#if !UE_BUILD_SHIPPING` (`UFUNCTION must not be inside preprocessor blocks`). After moving them out, `Build.bat -NoHotReloadFromIDE` reported `Result: Succeeded`, 30.13 seconds, `[3/5] Link [x64] UnrealEditor-DriftSignal.dll`. Not run in a play session.

## 2026-11-18 — Windows packaging script

- `Tools/package_win64.bat` calls `RunUAT.bat BuildCookRun` for Win64 Shipping, cooks `/Game/DriftSignal/Maps/Graybox` only, and archives to `D:\DriftSignal_Build`. It was not run.
- `Documentation/PACKAGING.md` covers the Graybox-must-exist requirement, a planning guess for time and size, and how to hand the Windows folder to someone.

## 2026-11-18 — Signal hardening

- Title and pause stop zone audio immediately, and a zone tick will not restart it or raise clarity until the car is driving. Overlapping zones report only the nearest one. Graybox signals spawn in the builder's space, and a second play destroys the previous set.
- `Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 78.23 seconds, `[7/9] Link [x64] UnrealEditor-DriftSignal.dll`. Not played.

## 2026-11-18 — Signal gating tests

- `FDSSignalRules` holds last-transmission gating, registered/locked counts, and the ending states Idle / Showing / Dismissed. The subsystem calls it. Automation tests are `DriftSignal.Signals.LastTransmissionOpen`, `DriftSignal.Signals.Count`, and `DriftSignal.Signals.Ending`.
- `Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 36.02 seconds, `[5/7] Link [x64] UnrealEditor-DriftSignal.dll`. The tests were compiled and not run.

## 2026-11-18 — Handover notes

- `CLAUDE.md` and `TECHNICAL_ARCHITECTURE.md` now describe the classes, console commands, and the `-NoHotReloadFromIDE` build. `Documentation/TEST_PLAN_M3.md` is the editor checklist. No code changed, so this step was not compiled.

## 2026-11-18 — Visible signal rings

- Each zone draws an orange ground ring and a dimmer half-radius ring. Both turn blue when the signal locks. The beacon stands on the east rim. Default radii are 1.5 times the old ones, and a saved builder that still has 40 / 35 / 30 / 25 m grows at play. First Contact moves to 8 m east of the spawn ring when it is still at the origin.
- The template gear/speed widget is not added while `ds.HUD` is on. `package_win64.bat` cooks `Content/DriftSignal/Graybox` or `Content/DriftSignal/Maps/Graybox`, whichever file exists. The graybox root and its meshes are static before they attach.
- `Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 73.67 seconds, `[5/7] Link [x64] UnrealEditor-DriftSignal.dll`. Not played. The package script was not run.

## 2026-11-18 — Session summary

- When a telemetry CSV closes, the same timestamp is written to `Saved/Telemetry/summary_<timestamp>.txt` and to `LogDriftSignal`. It records session length, drift counts, median and max duration, time in each band, and one block per signal.
- `Tools/analyze_telemetry.py --latest` reads the newest `drift_*.csv` and prints per-signal time, drift time, max clarity, and drift-band mix from `signal_id` and `clarity`.
- `Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 44.61 seconds, `[4/5] Link [x64] UnrealEditor-DriftSignal.dll`. The summary was not generated in a play session.

## 2026-11-18 — Playtest log and build stamp

- Editor and Development sessions append the session summary to `Documentation/PLAYTEST_LOG.md`, headed with the date, `v11`, and the git short hash. Shipping does not.
- `DriftSignal.Build.cs` defines `DS_GIT_HASH` from `git rev-parse --short=7 HEAD`, or `unknown` if git fails. The title and pause screens draw `v11 · hash` at the bottom left.
- `Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 94.29 seconds, `[5/7] Link [x64] UnrealEditor-DriftSignal.dll`. Not played.

## 2026-11-18 — Graybox drift pads

- Every graybox signal now sits on a flat, open pad, and roads only connect pads. New `FDSGrayboxPad` array on `ADSGrayboxBuilder`: center (surface Z), X/Y size, thickness, part color, and optional edge rails that open wherever a road starts or ends on that edge.
- Pads: First Contact 130 x 110, Harbor (inside the port loop) 84 x 100, Concrete Echo (end of the warehouse street) 90 x 100, hill base, Hairpin 1 50 x 80, Switchback landing 90 x 90, Summit 80 x 80.
- Warehouse street 16 → 30 m. Hill road 12 → 20 m in three legs at 6.0%; each leg ends on a flat pad, and those pads are the hairpins. Old Hill 4 (9.8%) is gone.
- Radii: First Contact 38, Harbor Static 32, Concrete Echo 34, Switchback 34, LAST TRANSMISSION 29 m. Each ring has 10–17 m to every pad edge. BeginPlay logs a warning for any signal that does not fit a pad with `SignalPadMarginMeters` (10).
- Port loop, pier, water, and the summit location are unchanged. The container yard shrank to the east half of the loop. Parking curbs are removed.
- `Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 35.65 seconds. Not opened in the editor and not played.

## 2026-11-18 — Night look

- New `ADSNightLook`: moon, purple-tinted sky light, height fog that also paints the sky, and an unbound post process with fixed exposure, bloom, tint, and vignette. Values live in `UDSNightLookSettings` (optional data asset).
- Low / Medium / High from the in-game graphics menu: 4 / 8 / 12 street lamp lights, moon shadows off / 50 m / 90 m, SSR off / on / on, volumetric fog High only. Applies within half a second, also from the pause menu.
- `ADSGrayboxBuilder` places 73 street lamps (pole + glowing head) and blue neon strips under warehouse roofs and around the container yard. `UDSLampLightPool` moves a few shadowless spot lights to the lamps nearest the camera and fades them before a hand-over.
- Night palette for the graybox parts. Rails and the start marker are no longer orange.
- Signal rings and beacons load `M_DS_Neon` when it exists, which removes the `EmissiveMeshMaterial` instanced-mesh warning. Material steps (Turkish): `Documentation/EDITOR_STEPS_NIGHT.md`.
- `DefaultEngine.ini`: Lumen GI and reflections off (SSR instead), ray tracing off, virtual shadow maps off, mesh distance fields off. `DefaultGame.ini` always cooks `/Game/DriftSignal/Materials`.
- `Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`. Not opened in the editor and not played.

## 2026-11-18 — Darker night fog

- First editor look: the whole world was washed light purple. Fog color is added as luminance and the +3 exposure brightened it about 8x; wet asphalt then reflected that bright sky.
- `UDSNightLookSettings` defaults: fog color 0.10/0.06/0.20 -> 0.016/0.009/0.032, density 0.035 -> 0.02, start 15 -> 25 m, max opacity 0.92 -> 0.85, high layer density 0.004 -> 0.0015 and falloff 0.002 -> 0.01.
- `Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 35.68 seconds. Not seen in the editor yet.

## 2026-11-18 — Darker ambient, softer beacons

- Second editor look (fog fix in, stamp `d404dff`): sky darker, but the ground was still pale lilac, the car evenly lit from every side, containers near a beacon white, rings blown out to white-cyan.
- Sky light intensity 0.6 -> 0.08; moon 1.5 -> 2.0 lux so shapes come from the moon instead of flat ambient.
- `ADSSignalZone` beacon light is now candelas and editable: `BeaconLightCandelas` 250 (was a hard-coded 12000 in project default units), `BeaconLightRadiusMeters` 35 (was 50). `BeaconEmissiveScale` 0.45 and `RingEmissiveScale` 0.35 scale the glow.
- `Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 29.23 seconds. Not seen on screen yet.

## 2026-11-18 — Lamps and neon actually built, darker moon

- Owner screen recording (20:06, 37 s): no street lamps and no neon anywhere, containers pure white, ground pale lilac, rings and beacons blown out, green debug line over the play view.
- Lamps and neon were never drawn in the saved Graybox level. `PartMeshes` was saved with the old nine parts, so the three new parts had no mesh slot and `AddPart` skipped them. The list is now transient and rebuilt from the components by name; a missing component logs a warning.
- Containers, water, and the start marker use the engine `BasicShapeMaterial`, whose color parameter is `Color`, not `BaseColor`. The builder now sets both, so those parts take their night colors instead of white.
- Ground plane roughness 0.6 and roads/pads 0.18 through the `Roughness` scalar on `M_DS_WetAsphalt`, so the big floor stops mirroring the sky.
- Moon 2 -> 0.3 lux. Ring glow 0.35 -> 0.15, beacon glow 0.45 -> 0.3.
- The green `DS v11 SIGNAL ...` line only shows with `ds.DriftDebug 1`.
- `Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 28.75 seconds. Not seen on screen.

## 2026-11-18 — Facades and hill supports

- Owner recording (20:55, 76 s): lamps, roof neon, dark ground, and container colors now show. Buildings still read as flat black blocks, and the raised hill roads float with nothing under them.
- Building boxes get pilasters, dim blue window bands (new `Window` part, no collision), and loading doors with a small lamp on long walls. All values are on the builder under Facade.
- Concrete pillars under raised roads and pads, under Supports.
- Sky light 0.08 -> 0.15 so shaded walls are not pure black. Beacon column glow 0.3 -> 0.2.
- `Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 27.18 seconds. Not seen on screen.

## 2026-11-20 — Imported models over the graybox

- New `UDSDistrictDressing` data asset and `UDSDistrictDresser` component. Roads use Megascans Asphalt Fresh, pads Airfield Concrete Floor, the ground Concrete Floor, all as ~10 m tiles so the texture repeats at a fixed size. Warehouses use Factory Pack `SM_full_hall`, containers `SM__Container`, hill and raised-pad rails Megascans guardrail, the pier Megascans concrete barrier with granite and metal bollards, pillars Rock Cliff, street lamps `Street_Light_A_01`. Barrel and pallet clusters and puddle decals sit in pad corners and outside every signal ring.
- Every slot is optional. A missing asset keeps the gray box. Replaced boxes are hidden but keep their collision.
- New builder parts `Barrier` (pier edge) and `Pillar` (supports).
- `Config/DefaultDeviceProfiles.ini`: world textures capped at 2048 on Windows (Megascans imported at 8K, Factory Pack at 4K).
- `Documentation/ASSET_REGISTRY.md` lists all 20 imported packs and the 5 that are not in the project yet (Hall Shell, three container packs, Rusty Metal Barrel).
- Not placed yet: neon signs, the LED sign, and the vending machine (text and logos not checked), the chain link fence (347,680 triangles), the low-poly barrel set (one merged mesh), Jersey Barrier, guardrail end piece, dirty concrete wall.
- Third-party packs are not in git.
- `Build.bat -NoHotReloadFromIDE`: first attempt failed (format string, a local named `Bounds` hiding the component member, `Max3` on mixed types); after the fix `Result: Succeeded`, 6.34 seconds. Not opened in the editor.

## 2026-11-20 — Hall Shell warehouses, mixed containers, rusty barrels

- All five missing packs are in: Modular Industrial Hall Shell (`Content/Spec3d_IndustrialHall`), Shipping Container PBR (`Content/Sayantan`), Containers and Freight Rusted (`Content/Fab/...`), Rusty Metal Barrel (Megascans). The two new top-level folders are git-ignored.
- Warehouses are clad from Hall Shell pieces: 4 m ribbed panels stretched up from a 2 m plinth, corner trim, eaves trim, roller doors about every 24 m on long walls, roof plates. Factory Pack's `SM_full_hall` stays as the fallback.
- Container yard: Sayantan 40 ft per slot, or two 20 ft end to end in about 30% of slots, blue and beige paint mixed with a fixed pattern.
- The Lucas row (six 20 ft containers in one mesh) and two Freight Rusted containers stand at their own size between Warehouse C and the pier. Neither fits one yard slot.
- Pad barrels are Rusty Metal Barrel.
- `Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 64.93 seconds. Not opened in the editor.

## 2026-11-20 — Unreal MCP bridge and night look pass

- The editor runs Epic's Unreal MCP server (`ModelContextProtocol` + `AllToolsets`) at `http://127.0.0.1:8000/mcp`. Both plugins are limited to the Editor target in the `.uproject`. `.mcp.json` is committed. Auto start is on in this machine's editor preferences (per user, not in git). `CLAUDE.md` has the MCP working rules.
- First look at the Graybox night in PIE through MCP. Before: exposure +3 made it read as dusk. The sky was a flat mid purple, the ground pale lavender, containers and the car lit as if in daylight, and no lamp pools were visible.
- `DA_NightLook` is now assigned to `DSNightLook_1`. It was not assigned before, so class defaults were in use. New values: exposure 1.3, moon 0.25 lux with a bluer color, sky light 0.12, fog color (0.020, 0.010, 0.042), fog density 0.012, max opacity 0.8, contrast 1.15, cooler scene tint, bloom 1.0, lamps 450 cd colored (0.32, 0.58, 1.0).
- New `DA_DistrictDressing`, assigned to the builder, sets road and pad `Max Roughness` to 0.2 (was 0.4). Everything else stays at class defaults.
- After: dark purple sky, dark ground, electric-blue roof neon, orange only on unlocked signal rings and beacons. Seen in PIE at the start, at all five signals, and on Warehouse street B.
- Not solved: at Low quality the engine sets `r.SSR.Quality 0`, so the road shows no reflections and the wet look is weak. The car body reads orange under lamp light.
- PIE FPS chart in the editor viewport (about 1175x472, not 1080p), Low quality, on an RTX 5050 Laptop GPU, not the RTX 3050 target: before 59.1 FPS (GPU 2.36 ms, render 3.86 ms, game 8.21 ms); after 59.3 FPS (GPU 2.44 ms, render 4.06 ms, game 8.40 ms). Capped at 60 by the editor.
- No C++ changed. Not built.

## 2026-11-21 — Night sky, Medium by default, gunmetal car

- The sky is now a sky sphere instead of fog. `DS_NightSkySphere` is the engine `SM_SkySphere` at scale 250 with the new `M_DS_NightSky`. Overhead is near-black navy. Near the horizon there is a faint warm city glow. It has stars (`T_Sky_Stars`), faint slow clouds (`T_Sky_Clouds_M`), and a visible moon with a small halo. Purple is down to a trace. Nothing was downloaded.
- Fog no longer paints the sky. New `FogCutoffDistanceMeters` (5000 m) on `UDSNightLookSettings`, applied with `SetFogCutoffDistance`. Fog still swallows distant buildings.
- `DA_NightLook`: moon pitch -45 (was -38), yaw 200 (was 35, so the moon is in front of the start view), 0.22 lux (was 0.25). Walls that face the moon are darker; ground light is about the same. Fog color (0.012, 0.010, 0.020), sky light color (0.16, 0.18, 0.35), lower hemisphere (0.02, 0.02, 0.03).
- First run applies Medium. `ADriftSignalPlayerController::FirstRunGraphicsLevel`, default 1. Low stays in the menu. Medium has `r.SSR.Quality 2`, so the wet road now reflects lamps and beacons.
- Car paint: `MI_DS_CarBody_Gunmetal`, a child of the template `MI_SportsCarBody` (Paint Tint 0.42 / 0.435 / 0.46, MetalPaintMetallic 0.4). It is set as an override on `chassis_Main` in `BP_DS_SportsCar`. The template assets are unchanged. It reads dark gunmetal in the open and silver under lamps. Orange is now only on signals.
- `Build.bat -NoHotReloadFromIDE` with the editor closed: `Result: Succeeded`, 53.26 s.
- PIE in a floating window (about 1920x1080 physical), Medium (TSR, `r.ScreenPercentage 71`), RTX 5050 Laptop, standing still. Start: 59.3 FPS, GPU 4.36 ms, game 7.70 ms. Warehouse street B: 59.1 FPS, GPU 4.66 ms, game 8.64 ms. Capped at 60 by the editor. Not measured on the RTX 3050 target.
- Removed 11 empty PIE entries (2026-11-20/21, drifts 0) from `PLAYTEST_LOG.md`.

## 2026-11-21 — Visual pass 2, stage A (headlights, car, sky, blur, radio panel, lamps)

Plan for all three stages: `Documentation/PLAN_VISUAL_PASS_2.md`.

- 11 Headlights: the template's `Headlight_L/R` on `BP_DS_SportsCar` were hidden. Now visible, 4000 cd, 45 m, no shadows, aimed forward 3° out and 4° down, cool white. New `MI_DS_CarChassis_Lit` (child of `M_SportsCarChasis`, `EmissivePower` 40) is on the chassis slot. Whether the tail lights show red was not seen; the chase camera never framed them clearly.
- 12 Car: `MI_DS_CarBody_Gunmetal` Paint Tint 0.36 / 0.375 / 0.40, metallic 0.65. New `CarFillLight` on `ADSVehiclePawn` (point light on the chase arm, lighting channel 1 only). On the BP it is 25 cd and 12 m. The chassis, glass, and wheels have channels 0 and 1. It reads gunmetal both in the open and under lamps.
- 13 Sky (`M_DS_NightSky`): clouds use a lat-long mapping with horizontal panning only, instead of a planar projection that repeated a non-tiling texture. They fade out above about 55° elevation. Colors moved toward navy-black. The moon disk is about half the size and dimmer, with a smaller halo. `DA_NightLook` bloom 1.0 → 0.6, fog color (0.008, 0.009, 0.016).
- 14 Motion blur off for the project: `r.DefaultFeature.MotionBlur=False`.
- 15 Radio panel: 420 x 96 px, navy at 55% opacity, blue accents. Hidden outside a signal zone. Values are `Config` properties on `ADSHUD` in `DefaultGame.ini`.
- 16 Lamp light: 180 cd (was 450), color (0.45, 0.62, 1.0), cone 8° / 55° (was 30° / 62°).
- 2 Lamps: 53 lamps (was 73). Roads: one every 65 m, all on one side (`bAlternateLampSides` false). Pads: one every 70 m along the edges (new `PadLampSpacingMeters`). Model: `Street_Light_A_05` from the Free Street Lights pack already in the project. Every bulb glows through `MI_DS_LampBulb` on the `Street_Light_Glass` slot. Spot lights fade in and out over `LampFadeSeconds` (0.8 s) instead of jumping between lamps.
- 17 Not found: no logo-like shape was seen on the warehouse walls checked (Warehouse street B, both sides of Concrete Echo). The owner was asked for the video frame.
- New dev command `ds.Play` (closes the title or pause menu).
- `Build.bat -NoHotReloadFromIDE`, editor closed: `Result: Succeeded`, 48.92 s.
- FPS chart, Medium, PIE window about 1920x1080, RTX 5050 Laptop, standing. Start before: 58.9 FPS, GPU 4.54 ms, game 8.42 ms. Start after: 57.8 FPS, GPU 4.39 ms, game 9.12 ms. Road before: 53.3 FPS, GPU 4.64 ms, game 10.04 ms. Road after: 59.6 FPS, GPU 4.54 ms, game 7.81 ms. Game-thread numbers include SlateInspector console traffic during the chart. Not measured on the RTX 3050 target.

## 2026-11-21/22 — Visual pass 2, stage B

- Builder: road curbs (15 cm), skyline cards with lit windows (new `Skyline` part, no collision), neon strip at the foot of every building, neon text signs (`Signs` array, `M_DS_NeonText`, frames from the Neon part).
- Dresser: `GroundMaxRoughness` (ground damp like roads), puddles only in the outer pad band (`PuddleEdgeBand`), a lamp over every warehouse door, barrels and a pallet against the wall beside every 2nd door. Pad corner props off (`PropCornersPerPad` 0).
- Map data: sea plane, dark outer apron, perimeter Jersey barriers on all sides, two new warehouses and a container yard in the empty west, pier-side stacks, night parking pad with stall lines, port crane, lookout bench and signs at the summit. Placed containers moved against Warehouse C and the east barrier.
- Signs: HALL 01, DOCK 3, NIGHT FREIGHT (pink), 88.4 FM, STATIC (violet), HALL 06, COLD STORAGE (salmon, far from signals), NIGHT LOT, LOOKOUT, LAST LIGHT.
- Fab sign packs not used: `Neon_Signs` texts read 泰格里斯 (Chinese for "Tigris", possibly a business name), 抽煙 ("smoking"), and one mirrored, unclear sign. The `Cyberpunk_animated_japanese_LED_neon_sign` first frame reads 居酒屋 (izakaya, a Japanese pub); its other 15 frames were not read. `Vending_Machine_2_LOWPOLY` reads "BLUE UP" (looks invented, not placed yet). Neon_Signs textures were not downscaled because the pack is unused.
- Color rule updated in `CLAUDE.md` (salmon/peach/warm pink allowed as rare accents away from signals).
- Builds: `Result: Succeeded` 30.79 s and 12.92 s (skyline window side fix).
- 2026-11-22, owner: use the Fab signs too. Two `Neon_Signs` blade clusters (Warehouse south-west south wall, Warehouse west 2 north wall) and two BLUE UP vending machines (night parking, beside HALL 06) are `PlacedProps`. The animated Japanese LED sign is a level actor pair on Warehouse east's north wall. `Neon_Signs` textures capped at 2048 (local pack). `ASSET_REGISTRY.md` updated.
- FPS chart, Medium, PIE window about 1920x1080, RTX 5050 Laptop, start point, standing: 59.3 FPS, GPU 4.76 ms, game 9.21 ms (stage A end: GPU 4.39 ms). Not measured on the RTX 3050 target.
- Shots: `Saved/MCPShots/pass2/B/before` and `after` (7 fixed editor-camera points, plus two sign close-ups).
- Not checked: driving over curbs, LED animation in PIE, signal orange after `ds.ResetSignals`.

## 2026-11-22 — Visual pass 2, stage C: signal scan

- Signals no longer show the tall light column or the floating ground rings. Each zone has a short antenna (6 m) just inside its rim with a small lamp that blinks in signal orange (steady blue once locked).
- Inside a zone: the static plays and the radio panel shows "E — SCAN". Band and waveform stay hidden, and clarity does not rise, until the player scans.
- E (new runtime Enhanced Input action, keyboard, mapped in the always-on context, active only while driving): over 2.5 s the ground boundary sweeps in around the circle, three zone lights come on one after another, and the target band appears on the HUD. Locking still needs the drift. Locked zones stay lit.
- New `UDSSignalScanSettings` data asset (`DA_SignalScan`): antenna size, blink, reveal time, boundary width and glow, zone light count, intensity, radius, cull distance, colors, prompt text. Radius stays per signal on the builder.
- Signal name labels over the zones are hidden in game.
- `Build.bat -NoHotReloadFromIDE`, editor closed: `Result: Succeeded`, 59.34 s.
- PIE after `ds.ResetSignals`: antenna seen from the start, prompt seen at Harbor Static, E started the scan (log "Scan started at HarborStatic", three times across sessions), band MID and the boundary seen after it. Shots: `Saved/MCPShots/pass2/C` (before = stage A after shots).
- Not measured: FPS for this stage (the PIE console stopped opening after focusing the viewport for the E key, and the chart does not dump on PIE stop). Not seen: the mid-reveal frame, the zone lights in a capture, a full lock after scanning, driving.

## 2026-11-22 — Lock round test (PIE through MCP)

- From `ds.ResetSignals`: `ds.Goto 2` + `ds.UnlockAll` put Harbor Static at 100%, FREQUENCIES 4/5, full blue boundary, steady blue antenna.
- After a PIE restart the saved lock loaded the same way: lit, blue, 100%.
- LAST TRANSMISSION (`ds.Goto 5`, unlocked): "E — SCAN" prompt with no band mark. E: log "Scan started at LASTTRANSMISSION", the orange boundary sweeping in (partial frame seen), then the full ring and MID marked on the HUD.
- The original save was restored afterwards (byte-identical to the backup). Empty PIE sessions were removed from `PLAYTEST_LOG.md`.
- Not tested: a real drift raising clarity to 100% and locking, the lock fragment audio, the ending. Keys cannot be held through MCP. The zone lights were not clearly visible in the captures.

## 2026-11-24 — Brighter blue night (owner playtest feedback)

- Owner: the scene was too dark and purple. Owner chose "brighter, blue night".
- `DA_NightLook`: exposure 1.3 → 1.9, moon 0.22 → 0.32 lux (color 0.6/0.74/1), sky light 0.12 → 0.24 with a bluer color (0.16/0.25/0.5), lower hemisphere 0.025/0.035/0.06, fog color 0.008/0.013/0.028, scene tint 0.9/0.97/1. A first try at exposure 2.4 looked like dusk and flattened the neon, so it was pulled back.
- `M_DS_NightSky`: the warm `CityGlowColor` (red above blue) made the horizon purple. Now cool 0.005/0.009/0.014. Horizon, zenith, and cloud colors are slightly bluer.
- `BP_DS_SportsCar`: headlights 4000 → 1500 cd (close walls burned to white). `CarFillLight` 25 → 18 cd with Specular Scale 0, which removes the bright spot on the hood.
- `DA_SignalScan`: zone lights 120 → 45 cd, radius 25 → 20 m (locked zones painted nearby containers saturated blue).
- NIGHT LOT: the text was on the north face only, so from the parking lot the frame looked empty. A second text faces the lot (no second frame).
- Shots: `Saved/MCPShots/pass3/before`, `after`. PIE at Harbor Static, Medium, 1080p window, 20.6 s: 59.68 FPS (vsync), GPU 4.41 ms, game thread 7.19 ms (RTX 5050 Laptop; the RTX 3050 target was not measured).
- Not checked in PIE: the headlights against a close wall (the scene in the owner's shots 1 and 4), the Fab neon cluster close up, Low and High quality.

## 2026-11-24 — Neon clusters off the doors; Claude playtest notes

- Both Fab `Neon_Signs` clusters sat on a hall door's edge, over the door top (owner: "saçma"). In `DA_DistrictDressing` `PlacedProps` they moved along their walls to empty wall: x -135 → -142 m and -80 → -76.5 m. Shots: `Saved/MCPShots/pass3/after/06_neonA_moved.png`, `07_neonB_moved.png`.
- Claude drove PIE (in-viewport) with desktop control after `ds.ResetSignals`, then put the owner's save back (byte-identical). Desktop control holds only one key at a time, so throttle + steer + handbrake together, and so a real drift and a drift lock, could not be done. What was seen:
  - E scan works at First Contact, Concrete Echo, Switchback, and LAST TRANSMISSION: the orange boundary and the band appear.
  - LAST TRANSMISSION at 0/5 still accepts the scan and shows the MID band, but clarity cannot rise (`CanLockZone` false). The only hint, "SIGNAL TOO WEAK", is drawn 4 m above the zone center, so it is off screen when the car is inside the zone.
  - The antenna lamp's off phase reads white like a street lamp head, and its on phase reads yellow-amber more than signal orange.
  - The Concrete Echo antenna stands right in front of the "88.4 FM" sign from the `ds.Goto 3` view.
- Two of Claude's PIE sessions were removed from `PLAYTEST_LOG.md`. The owner's 20:38–20:41 sessions stay.

## 2026-11-24 — Last transmission hint and antenna lamp color

- LAST TRANSMISSION while other signals are open: E no longer scans it, and the radio panel shows "SIGNAL TOO WEAK — LOCK N MORE" (steady, signal orange) where the scan prompt would be. N counts the other signals still open. The text is `WeakSignalPrompt` in `DA_SignalScan` (`{Left}` is the count). The floating "SIGNAL TOO WEAK" over the zone stays.
- Antenna lamp: the off-phase glow share is now data (`AntennaLampOffShare`, was a 0.08 constant in code). `DA_SignalScan` now stores emissive 4 → 0.5 and off share 0.4. At 4 the on phase tonemapped to cream-yellow; now both phases read orange and stand apart from the white-blue street lamps. C++ defaults: emissive 1.2, off share 0.25.
- New `UDSSignalSubsystem::GetSignalsLeftBefore`, `ADSSignalZone::IsSignalTooWeak` / `GetWeakSignalPrompt`. `BeginScan` returns false while the signal is too weak.
- `Build.bat -NoHotReloadFromIDE`, editor closed: `Result: Succeeded`, 39.18 s.
- PIE after `ds.ResetSignals` (in-viewport, desktop control):
  - At LAST TRANSMISSION (0/5), the panel read "SIGNAL TOO WEAK — LOCK 4 MORE", and E showed no boundary and no band.
  - At Harbor Static, E still scanned: orange boundary, MID band.
  - Zoomed antenna frames show orange in both phases.
  - The owner's save was put back (byte-identical); Claude's PIE session was dropped from `PLAYTEST_LOG.md`.
- Not tested: the panel at 1–3 locked (the count changing), and a fully unlocked last transmission scanning after 4/5. `ds.UnlockAll` could show the second; it was not run.

## 2026-11-24 — Light column back instead of the antenna

- Owner: the antenna looked worse standing in the road, so bring back the earlier column.
- New `bColumnMode` (default on) in `UDSSignalScanSettings`. The antenna pole itself glows in the zone color with `ColumnEmissive`, the lamp cube is hidden, and the point light moves near the ground (`ColumnLightHeightMeters` 0.8). With the mode off, the short antenna and lamp come back.
- `DA_SignalScan` values:
  - Height 60 m, width 1 m, as the stage-B column was.
  - `BlinkOnFraction` 1, so the column is steady.
  - `ColumnEmissive` 0.15. At 0.4 the orange column read pale yellow up close.
  - Light 120 cd, radius 25 m.
- `Build.bat -NoHotReloadFromIDE`, editor closed: `Result: Succeeded`, 39.52 s.
- PIE (in-viewport, after `ds.ResetSignals`, then `ds.UnlockAll`):
  - The unlocked column reads saturated orange with an orange pool at its foot. Locked columns are blue and visible from across the district.
  - At 4/5, E at LAST TRANSMISSION now scans: orange boundary and MID band.
  - The owner's save was put back (byte-identical), and Claude's PIE session was dropped from `PLAYTEST_LOG.md`.
- Not seen: the column from the hillside or Low quality. The editor showed a "Memory Pressure Warning" during this PIE.

## 2026-11-25 — Readable signal zones, start marker removed, ds.Drive

- Owner: the signal area was not visible, and there was a rectangular box in the middle of the field.
- Signal zones show a dim dashed orange ring at their edge before the scan. Settings in `DA_SignalScan`: `BoundaryPreScanShare` 0.45 of the boundary glow, one segment in `BoundaryPreScanDashEvery` 2. E clears it and the solid ring sweeps in as before. A reset zone goes back to the dashed ring.
- The box was the builder's "Player start marker" (`Marker` part, 1×1×3 m, blue at (0, 16) m), left over from the graybox. It was removed from the map's `Boxes` (48 → 47). The C++ default list for a new builder still has it.
- New development-only `ds.Drive Throttle Steer Handbrake Seconds [...]` through `UDSScriptedInputComponent`, added to the pawn at runtime. It holds several inputs at once. A steer of S/M/D holds that band with keyboard-style -1/0/+1 steering. `ds.Drive stop` zeroes the inputs.
  - Telemetry showed the inputs applied exactly.
  - One scripted entry reached MID, and another reached DEEP. No scripted run held a band for the 2 s a lock needs; drift and lock testing stays with the owner.
- `Build.bat -NoHotReloadFromIDE`, editor closed: `Result: Succeeded` (29.7–32.3 s, three builds).
- PIE (in-viewport): the dashed ring showed at First Contact before the scan, and after E the solid ring and DEEP band showed. An editor capture at the start point no longer shows the box.
- Owner telemetry 2026-11-24 21:15: 4.9 s of drift inside First Contact with clarity 0%, most likely because there was no scan.

## 2026-11-25 — Signals whitish blue, locked columns off

- Owner: did not like orange signals; back to the whitish blue.
- `DA_SignalScan`: `SignalColor` (1, 0.42, 0.08) → (0.72, 0.86, 1.0). `LockedColor` stays electric blue (0.2, 0.62, 1.0).
- New `bHideColumnWhenLocked` (default on): a locked signal's column and its light switch off. Only the blue ground ring stays, so the open signals are the ones you see from afar.
- HUD: the orange constant is gone.
  - New config colors `SignalColor` (0.72, 0.86, 1.0) and `WarningColor` (1.0, 0.45, 0.58) in `DefaultGame.ini`.
  - `SignalColor` is used for the required-band mark, the weak-signal line, SIGNAL LOCKED, the title, PAUSED, the frequency count, and "SIGNAL TOO WEAK". SPIN uses `WarningColor`.
- `CLAUDE.md` color rule rewritten to match.
- `Build.bat -NoHotReloadFromIDE`, editor closed: `Result: Succeeded`, 47.52 s.
- PIE (in-viewport, screenshots in `Saved/MCPShots/pass3/color`):
  - At 0/5, the columns are whitish blue and FREQUENCIES 0/5 is whitish.
  - After `ds.UnlockAll`, the locked columns are gone, the blue ring stays at First Contact, and SIGNAL LOCKED and the DEEP mark are whitish.
  - The test save was moved to `Saved/MCPShots/savebackup`, so the game still starts fresh.
- Not seen: the title and pause screens, SPIN in the new pink, the last transmission's column at 4/5.

## 2026-11-25 — Auto scan on entering a zone

- Owner: the "E — SCAN" prompt blocked play, so the scan step is removed.
- New `bAutoScanOnEnter` in `UDSSignalScanSettings` (default on). The zone calls `BeginScan` as soon as the player's car is inside, so the boundary, zone lights and band appear with no key press. `BeginScan` still refuses a too-weak last transmission, so that zone keeps "SIGNAL TOO WEAK — LOCK N MORE". With the flag off, the E prompt flow is unchanged.
- `Build.bat -NoHotReloadFromIDE`, editor closed: `Result: Succeeded`, 40.38 s.
- PIE (in-viewport): `ds.Goto 1` with no key pressed showed the DEEP mark, the waveform, and the full ring at First Contact (`Saved/MCPShots/pass3/color/03_autoscan.png`).
- Not seen: driving into a zone from outside, as opposed to a teleport.

## 2026-11-25 — Generated audio downloaded

- Generated on fal.ai with the owner's account: a 120 s synthwave track (CassetteAI), its Demucs stems, and five voice lines (ElevenLabs, voice Brian). That includes LAST TRANSMISSION. Owner decision: one non-personal line for both builds.
- Downloaded to `RawAudio/` (git LFS, outside `Content/`): `Music_Main.wav`, `Stem_Other/Bass/Drums/Piano.wav`, `Voice_*.mp3`. The guitar stem was nearly silent and was dropped. The music layer order is now one stem per regular signal (`AUDIO_PLAN.md`).
- Added the files to `ASSET_REGISTRY.md`.
- Not imported into Unreal. No code yet. Nobody on the coding side has listened to the files.

## 2026-11-25 — Adaptive music and lock voice lines

- New `UDSMusicSettings` (`DA_Music`) and `ADSMusicDirector` (`DS_MusicDirector` in Graybox). There are four stems, and one fades in per lock: other, bass, drums, piano. The music ducks to 50% inside an open zone and to 30% while a lock fragment plays.
- New `UDSSignalData::LockFragment`, which plays once on a new lock through the zone's `FragmentAudio`. It is not spatialized and goes through a radio filter: `FragmentVolume`, `FragmentHighPassHz` 250 and `FragmentLowPassHz` 4500 in `UDSSignalScanSettings`. The builder's `FDSGrayboxSignal::LockFragment` sets it for the five graybox signals.
- LAST TRANSMISSION ending text is now the chosen line, set as the builder default.
- New dev command `ds.Lock` locks the zone the car is in as a real lock.
- Imported the audio as `/Game/DriftSignal/Audio/SW_*`. The music assets loop with Virtualization Mode Play When Silent.
- `Build.bat -NoHotReloadFromIDE`, editor closed: `Result: Succeeded`, 84.91 s.
- PIE through MCP, checked with `au.DumpActiveSounds`. The layer volumes, ducking, the Concrete Echo fragment, and the reset fade-out all behaved as designed.
- Not checked: four locks, the 120 s loop point, the ending with its voice line. Nobody on the coding side has listened to any of it.

## 2026-11-25 — Sea and respawn

- Owner: the car fell into the sea, the sea looked like a flat blue road, and a flipped car should respawn.
- Graybox map (through MCP): the ground now ends at the pier edge. A 3.5 m `Quay wall` replaces the old water strip, and the `Sea` sits 1.5 m below the pier.
- New `M_DS_Water` material, used by the builder's Water part. Its procedural waves come from one Custom node with world-space normals. New builder setting `WaterRoughness` 0.06.
- New `UDSRecoveryComponent` on the car. It respawns on the nearest road after 2 s flipped (on its side counts) or 0.4 s in the sea or off the map, then fades in from black. R and Backspace respawn too. Settings are in `UDSVehicleTuning`, category Recovery.
- `ds.Respawn` uses the same path. The template's timer flip check is turned off.
- `Build.bat -NoHotReloadFromIDE`, editor closed: `Result: Succeeded`, 61.47 s.
- PIE through MCP:
  - A car dropped over the sea came back on the pier road, upright.
  - A car turned upside down on the road was back on its wheels about 2 s later.
  - The view from the hill shows the sea as a dark band with moon glints (`Saved/MCPShots/sea/`).
- Not checked: the R and Backspace keys, driving off the pier for real, the sea up close while moving.

## 2026-11-25 — Minimap and speed

- Speed shows top right as a large km/h number with a bar under it; the frequency count moved below it.
- The minimap (new `DSHUDMinimap`) shows bottom left:
  - the whole district, not scrolling, rotated so the sea is at the bottom;
  - roads and buildings from the builder;
  - signal rings: whitish blue when open, electric blue when locked, faded for a last transmission that is still too weak;
  - the car as a triangle.
- Sizes, rotation and colors are `Config` values on `ADSHUD`, in `DefaultGame.ini`.
- The module now depends on `RenderCore`, for `GWhiteTexture` in the canvas triangles.
- `Build.bat -NoHotReloadFromIDE` ran twice, the second time after enlarging the speed text and dimming the roads: `Result: Succeeded`, 44.18 s and 35.37 s.
- PIE, driving with `ds.Drive`: both elements are drawn (`Saved/MCPShots/hud/02_*`).
- Not seen: locked rings on the map, other screen sizes.

## 2026-11-25 — Radio dial and sonar map

- Owner spec. Removed the top-right speed, the FREQUENCIES text, and the square minimap (`DSHUDMinimap`).
- Bottom right: the radio dial.
  - A half-circle speed arc (0–200 km/h) with notches, and the speed number with KM/H under it.
  - SHALLOW / MID / DEEP boxes. The current band is filled. Inside a scanned zone the required band gets a bright frame, and the right band pulses.
  - Five signal dots with n/5.
- Bottom left: the sonar.
  - A round map, 250 m range, with the car in the middle pointing up and the map turning with it. It shows roads and buildings, a 3 s sweep, ping rings on open signals, blue dots for locked ones, and a faded last transmission. Out-of-range signals sit on the rim as arrows.
  - To the right, the nearest open signal's name and distance.
- New `UDSHUDStyle` data asset (`DA_HUD`, created through MCP) holds all sizes, colors, range and timing. They scale with the screen height. The corners hide on title, pause and ending.
- `Build.bat -NoHotReloadFromIDE`, editor closed: `Result: Succeeded`, 40.18 s. After adding `DialTrackAlpha`: `Result: Succeeded`, 39.20 s.
- PIE through MCP (`Saved/MCPShots/corners/`):
  - Both corners showed inside Harbor Static with MID framed.
  - After `ds.Lock` the dial read 1/5 and the label moved on.
  - Neither corner shows on the title screen.
- Not seen: the match pulse during a real drift, the dimmer track, the ending.

## 2026-11-30 — Skid marks

- Owner decision: package last, after the features and polish. Recorded in `ROADMAP.md`.
- New `UDSSkidMarkComponent` on the car. While `UDSDriftComponent` reports a drift above 15 km/h, each rear wheel on the ground lays a 22 cm rubber strip every 35 cm.
  - Rear wheels are found by axle type.
  - Each wheel has one world-space instanced mesh of up to 500 strips; after that the oldest strips are reused.
  - There is no collision or shadow.
- New `UDSDriftFXSettings` data asset (`DA_DriftFX`, created through MCP). It holds color, roughness, width, segment length, lift, thickness, the limit, and an option to also mark on wheel skids (off).
- `Build.bat -NoHotReloadFromIDE`:
  - First run: compile OK, link failed with `LNK1104` because the editor was open.
  - Second run, editor closed: `Result: Succeeded`.
  - After switching to the cube strips: `Result: Succeeded`, 53.67 s.
- PIE through MCP: after a scripted drift, two dark curved marks show in the headlights (`Saved/MCPShots/skid/07_*`).
- Not seen: marks on the roads and the hill, and the strip limit being reached.

## 2026-11-30 — Tire smoke

- New `M_DS_Smoke` material, made through MCP: translucent, lit, and two-sided, so the city and headlights light it. The puff shape is a soft round mask with light moving noise. Per-instance fade goes in through a VertexInterpolator, plus a per-instance random value. Parameters: `BaseColor`, `Opacity`, `EmissiveStrength` (0.2).
- New `UDSTireSmokeComponent` on the car.
  - While drifting above 20 km/h, each rear wheel puts out 12 puffs per second from a fixed pool of 64 camera-facing quads in one instanced mesh.
  - Each puff keeps half the car's speed, rises, grows from 0.6 m to 4 m, and fades over 2 s.
  - Each frame the pool is moved with one batch update; instances are never added or removed.
- Smoke settings added to `DA_DriftFX`. The asset stores the tuned values (life 2 s, inherit 0.5, end size 4 m). The rear-wheel lookup is shared with the skid marks (`DSDriftFX::FindRearWheels`).
- `Build.bat -NoHotReloadFromIDE`, editor closed: `Result: Succeeded`, 38.76 s. No later C++ change.
- PIE through MCP: 20–46 puffs alive during a drift.
  - For the screenshot the puffs were held for 30 s and the car was stopped in front of them. A soft white-blue trail of puffs shows along the drift line (`Saved/MCPShots/smoke/12_frozen.png`).
- Not checked: how much smoke the chase camera sees in a normal fast drift, and the frame cost.

## 2026-12-01 — Owner playtest fixes (smoke, sea, column)

- **Smoke.** The owner's telemetry (`drift_20261130_005944.csv`) shows 12 detected drifts at 60–190 km/h, so the smoke was being made. The puffs kept only half the car's speed and fell behind the chase camera. `PuffInheritVelocity` is now 0.9 (C++ default and `DA_DriftFX`) and `PuffDrag` 0.5.
- **Sea.** `M_DS_Water` was on the sea; the waves were just too weak to read on a dark sea with a dark sky.
  - `WaveStrength` is now 3 and `WaveSpeed` 1.2.
  - A second Custom node adds emissive: moon glints, wave crests, and a grazing sheen. Parameters: `GlintStrength` 2, `CrestStrength` 0.3, `SheenStrength` 0.12, `GlintColor`, `MoonDirection` (copied from `M_DS_NightSky`).
  - The moon is over land, so its glints do not fall on this sea.
- **Column.** New `bColumnAtCenter` (default on). In column mode the light column stands at the zone center, so heading for it puts the drift in the middle of the zone. It has no collision.
- `Build.bat -NoHotReloadFromIDE`: `Result: Succeeded`, 74.44 s. Two other UnrealEditor processes were running and did not lock the DLL.
- PIE through MCP: from the hill the sea reads as a lighter band. At car height on the pier, the barrier hides most of the water.
- Not seen: the centered column, the smoke in a real drift, the sea in motion. The owner's playtest save (2 of 5 locked) was left as it is.

## 2026-12-01 — Sea uncovered

- Owner screenshot: "this doesn't look like sea, and why are there houses in the middle of it?"
- Cause: the map's `Outer apron` reached south to y −750 m. It lay over the sea (which is 1.5 m lower) from the pier out to about 540 m, so what looked like flat sea was the apron. The skyline cards (ring 900–1700 m, `SkylineMinDirectionY` −0.3) partly stood on that southern part.
- Fixed through MCP and saved in `Graybox.umap`: the apron now runs from the pier edge (−207.5 m) to +2250 m, and `SkylineMinDirectionY` is 0.15 on the map's builder.
- PIE: from the pier the sea shows waves to the horizon with nothing on it (`Saved/MCPShots/sea3/01_pier.png`).
- The C++ default `SkylineMinDirectionY` is still −0.3. Only a newly placed builder uses it.

## 2026-12-01 — Sea: darker, no moiré

- Owner: the sea looked too bright, and from a distance it looked like a pixelated screen.
- `M_DS_Water`: in both Custom nodes each wave now fades out at about 60 of its own wavelengths from the camera (band-limiting). Small waves no longer alias into moiré at a distance.
- Glow mostly off: `CrestStrength` 0.03, `SheenStrength` 0.02. On the map's builder `WaterRoughness` went from 0.06 to 0.15.
- PIE from the pier: dark navy sea with soft swells, no moiré (`Saved/MCPShots/sea4/01_pier.png`).
- Not checked: the sea in motion while driving.

## 2026-11-30 — Sea: waves run one way

- Owner video: the sea seemed to rock back and forth.
- Cause: the six waves in `M_DS_Water` pointed in nearly opposite directions (+X and −X, +Y and −Y), and opposing waves make standing waves.
- All six now run toward the shore (+Y), spread within about 35°, with the same wavelengths and heights. Changed in both Custom nodes and saved.
- PIE from the pier: parallel swells of varied size (`Saved/MCPShots/sea5/seq.png`). Stills cannot show the motion, so the owner should confirm it.

## 2026-11-30 — Sea: no blinking to black

- Owner: from LAST TRANSMISSION the sea went black for a moment, then came back.
- Owner video (`Screen Recording 2026-11-30 165147.mp4`, 123 frames): the band just under the horizon drops from about 59 to 54 luma on single frames (15, 18, 23, 40, 109) and recovers on the next frame.
- Likely cause: screen-space reflections. The night look turns SSR on for the wet roads, and at grazing angles the far sea's SSR keeps hitting and missing the sky, falling back to near-black on a miss.
- `WaterRoughness` on the map's builder went from 0.15 to 0.65, above SSR's default `ScreenSpaceReflectionMaxRoughness` 0.6 (`Scene.cpp`). The project does not change that value. Roads keep their SSR.
- `CrestStrength` went from 0.03 to 0.06, so the wave texture still reads without the reflection.
- I could not reproduce the blink in PIE (still and slightly turning views were steady), so the fix is not proven. The owner should check from the same spot.

## 2026-12-02 — Start and ending polish, credits

- Owner, 2026-12-02: smoke (10), the sea (11), and the centered signal column (12) are fine in play. Audio (7): the owner remembers nothing wrong; no mix change.
- The title screen comes up out of black when the level starts (`TitleFadeInSeconds` 1.5) and after Quit to title. TUNE IN fades the scene in from black (`DriveFadeInSeconds` 1.2). Real time, so pause does not stop it. Both are config values on `ADSHUD` in `DefaultGame.ini`.
- Music fades out under the last transmission ending screen (`EndingShare` 0, `EndingFadeSeconds` 6 in `UDSMusicSettings`; `DA_Music` gets the C++ defaults until it is saved with other values) and comes back after Enter.
- Credits: a new title option CREDITS (title is now TUNE IN / FREQUENCIES / CREDITS / QUIT) shows a looping credits roll; Enter or Esc goes back. The roll also opens after the ending is dismissed and returns to driving. Text is `CreditsLines` in `DefaultGame.ini` (`#` = heading, empty = gap), taken from `ASSET_REGISTRY.md` for the assets in use.
- Built `DriftSignalEditor` Win64 Development: succeeded. Not seen in PIE or played.

## 2026-12-02 — Title screen redesign (step 1 of 3)

- New `ADSTitleStage`, placed in Graybox as `DS_TitleStage` at the pier's east end looking toward the crane. While the title is up, the car waits on `CarSpot`, the camera drifts slowly (30 s pass, 1.2 m, 1.5°), a look-only signal column with its dashed ring stands at `ColumnSpot`, and a quiet procedural static plays. TUNE IN blends to the car's camera in 1.6 s instead of the fade from black; driving starts from that spot. Quit to title puts the car back.
- `ADSSignalZone::bDisplayOnly`: column and ring only, no trigger, no audio, not registered (n/5 unchanged). The title's column is hidden outside the title.
- Title layout from the owner's design reference: left shade, thin frame line, "● 98.7 MHz — STATIC", DRIFT//SIGNAL logo with orange flickering slashes, tagline, TUNE IN / FREQUENCIES n/5 / QUIT with an orange arrow, a slow wave line, and "↑ ↓ SELECT  ENTER CONFIRM". FREQUENCIES opens the locked list in the same layout. CREDITS left the title (credits come after the ending in step 3).
- Fonts: `DisplayFont`, `BodyFont`, `DisplayTypeface`, `BodyTypeface` in `DefaultGame.ini`; empty uses engine Roboto (BoldItalic and Regular). Colors: `MenuAccentColor`, `MenuTextColor`, `MenuMutedColor`, `MenuShadeColor`, `MenuLineColor`.
- Music on the title: only the first stem, at `TitleFirstStemShare` 0.35 (`UDSMusicSettings`).
- Built `DriftSignalEditor` Win64 Development: succeeded. Seen in PIE through MCP: title layout, car, column, and `ds.Play` blending to the chase camera with the HUD back. The column-hiding and frame-line fixes were built after those captures and not seen. Not heard: static or stem. FPS not measured.

## 2026-12-02 — Final screen (step 2 of 3)

- Title wave: its height now eases to nothing on the way right, so it settles into the flat line without a kink (owner: the wave went flat abruptly).
- New menu mode `Ending`. When the last transmission locks, driving stops and the scene blurs and darkens (`EndingBlurSeconds` 1.5, `EndingDarken` 0.8 in `DefaultGame.ini`). The message types out as before (Enter skips the typing), then Enter shows the 5/5 screen: "● LAST TRANSMISSION — LOCKED", five rising bars that light one by one (four whitish blue, the last orange, soft glow), the count, FREQUENCIES, a calm blue wave, "All signals locked. The city is quiet now.", and "ENTER CONTINUE" bottom left. Enter goes to the credits (rework in step 3). Lines are `EndingLockedLine` and `EndingQuietLine` in the HUD config.
- Blur: depth of field on an unbound post process component on the HUD (focus 10 cm, f/1, 120 mm sensor). The HUD actor is no longer hidden, because a hidden actor's post process component is disabled. Low quality has no depth of field, so there it only darkens.
- Music: every stem plays under the ending screens (`EndingShare` now 1, all layers forced in); the lock fragment still ducks it.
- Dev console `ds.Enter`: presses Enter in the open menu or ending.
- The old canvas ending (`DrawLastTransmission`) is gone.
- Built: succeeded. Seen in PIE through MCP after `ds.UnlockAll`, `ds.Goto 5`, `ds.Lock`, `ds.Enter`: the darkened message with ENTER CONTINUE, then the blurred 5/5 screen with bars lighting in turn (`Saved/MCPShots/ending/`). Those shots had `EndingDarken` 0.62; 0.8 is not seen. Not heard: all stems under the ending. `ds.ResetSignals` ran after the check, so the editor save is empty.

## 2026-12-02 — Final screen polish (owner feedback)

- One shared backdrop for both ending screens (`DrawEndingBackdrop`): depth-of-field blur, dark purple layer (`EndingDarken`), and a new vignette (`EndingVignette` 0.55, four edge bands blended to clear inside the middle).
- 5/5 screen redrawn as one centred group sized to about half the screen height: small spaced label, five rounded bars without frames, with a soft three-layer glow, lighting left to right; "5/5" in a heavy upright weight; "FREQUENCIES" in a light weight with wide spacing; a thin (1.5 px) electric blue wave (`EndingWaveColor`), low and calm, about 1.35× the text width, fading at both ends; a smaller, dimmer closing line.
- Font styles in `FDSHUDText`: Logo, Heavy, Body, Light. `BodyLightTypeface` in the HUD config picks the light weight of a custom body font; without one, Roboto Light.
- `MenuAccentColor` is now linear (1, 0.12, 0.01), a vivid orange; (1, 0.36, 0.08) showed as peach. This also changes the title's slashes, arrow, and ENTER.
- Built: succeeded. Seen in PIE through MCP before the last size step: the shared backdrop under the message, and the 5/5 group with rounded glowing bars and the vivid orange (`Saved/MCPShots/ending/06`–`08`). The final sizes (group about 47% of the height) and the thinner wave were built after that and not seen. `ds.ResetSignals` ran after the check.

## 2026-12-02 — 5/5 screen back to its first version; message typed with the voice

- Owner: the first 5/5 screen was better and the purple looked artificial. The 5/5 screen and its background are back to the first version (large layout, square bars, `EndingDarken` 0.62, no vignette, accent orange (1, 0.36, 0.08) as before, which also covers the title). The ending screens still share one backdrop function, `DrawEndingBackdrop`; its vignette (`EndingVignette`) stays in the code at 0 (off). The font styles and rounded-rect helper stay for later use.
- Owner: the text did not match the voice. The last transmission message now types along with its voice: it starts `EndingVoiceLeadSeconds` (0.3 s) after the lock and finishes when the lock fragment ends (`USoundBase::GetDuration`, stored by `UDSSignalSubsystem` as `GetEndingVoiceSeconds`). Full stops, question and exclamation marks, and line breaks hold for `EndingSentencePauseChars` (8) characters of time, commas for `EndingCommaPauseChars` (4). Without a voice the old fade plus 25 characters per second applies.
- Built: succeeded. Not seen or heard in PIE; nobody on the coding side has heard whether the letters now land with the words.

## 2026-12-02 — 5/5 hold and credits (step 3 of 3)

- Owner: the 5/5 screen went by too fast. It now stays at least `EndingSummaryHoldSeconds` (4 s): Enter before that is ignored, and its ENTER CONTINUE hint shows only once Enter is taken. Any ending screen and the credits also ignore Enter for `EndingInputGraceSeconds` (0.6 s) after they open, so a double press cannot skip the next screen. The bars light more slowly (0.55 s apart, 0.4 s fade; text fade 1.2 s).
- Credits rebuilt from the owner's reference: on the same blurred backdrop as the ending, the logo, "A GAME BY YAĞMUR ÖZTÜRK" widely spaced, two columns meeting at the middle (left right-aligned: DESIGN · CODE · LEVEL, MUSIC & VOICES, ENVIRONMENT ASSETS; right left-aligned: ENGINE, FONTS), and "Thanks for listening." with a soft glow. They stand still for `CreditsHoldSeconds` (4 s), roll up at `CreditsScrollSpeed` (40 px/s at 1080), and once off screen the game goes back to the title (which fades in from black). Enter or Esc skips to the title; "ENTER SKIP" sits bottom left.
- Text is the new data asset `DA_Credits` (`UDSCreditsData`: Byline, Entries with Heading, Text, Column, Closing), made through MCP with the owner's starting text. FONTS reads "[font names]" until the fonts are chosen. The HUD finds it through `CreditsAsset` in `[/Script/DriftSignal.DSHUD]`; missing, it uses the class defaults (the same text).
- The old one-column credits and its `CreditsLines` (with the Fab author names) are removed from code and `DefaultGame.ini`. The title no longer has a CREDITS entry; credits follow the ending only.
- Built: succeeded. Seen in PIE through MCP: the message, a quick second Enter ignored on the 5/5 screen, then the credits fading in and rolling up (`Saved/MCPShots/credits/`).
- Logo weight: the Roboto fallback typeface for the logo was "BoldItalic", which Roboto does not have (its names are "Regular", "Bold", "Italic", "Bold Italic", "Light"), so the logo and the 5/5 count had dropped to Regular since the font-style change. Back to "Bold". The title wave has a 1.5 px floor so its thin end does not break into dashes in small windows. Built after the credits check; not seen.
- After the roll the title came back (seen, with the blur still clearing).
- Credits closing line: "Thanks for tuning in." (owner, 2026-12-02), matching TUNE IN on the title. Set in `DA_Credits` through MCP and saved; the C++ default in `UDSCreditsData` changed to the same text but was not built (the editor was open).

## 2026-12-02 — Car underglow

- `ADSVehiclePawn::UnderglowLight`: a shadowless rect light under the body, facing the ground, blue. Static; it does not react to signals (owner). Values on `BP_DS_SportsCar`, set through MCP and saved: intensity 1100 (unitless), color (0.04, 0.24, 1), attenuation 520 cm, source 220 × 420 cm, 32 cm above the mesh origin. The C++ defaults (40 unitless, lighter blue) were too weak to see.
- Built: succeeded. Seen in PIE through MCP on the title stage: a blue pool under and around the car (`Saved/MCPShots/underglow/04_wide.png`). Not seen: while driving and drifting, Low quality, cost on the RTX 3050.

## 2026-12-02 — Black paint and blue livery

- `M_DS_CarBody`: a copy of the template `M_SportsCarBase` (the template stays untouched) with a livery mask. A Custom node projects two masks in the body's local space, so the car's UVs do not matter: the side graphic from local ±Y (front of the graphic toward +X, the nose), the hood graphic from above (normal z > 0.6). The mask blends `Paint Tint` to `LiveryColor`, and `LiveryGlow` adds the livery color as emissive. Placement is `LiveryBoundsMin/Max` (the body's bounds) and `LiverySideRect` / `LiveryHoodRect` (0..1 ranges along length and height or width).
- `MI_DS_CarBody_Livery`: near-black paint (0.008, 0.008, 0.012), metallic 0.75, livery (0.02, 0.25, 1), glow 0.6. `BP_DS_SportsCar` `Chassis_Main` slot 1 now uses it (was `MI_DS_CarBody_Gunmetal`, kept).
- Masks from the owner's Gemini drawings; see `ASSET_REGISTRY.md`.
- No C++. Seen in PIE through MCP on the title stage, the car turned side-on: black body, glowing blue blades on the side, blue underglow (`Saved/MCPShots/livery/04_glow.png`). Not seen: the hood graphic, the far side, close up while driving.

## 2026-12-02 — Menu fonts: Exo 2 and Share Tech Mono

- Owner imported Exo 2 (Regular, Bold, Black Italic) and Share Tech Mono into `Content/DriftSignal/UI/Fonts` (one Font Face and one Font per file). Two family fonts were made through MCP: `DS_Display` (typefaces Regular, Bold, BlackItalic) and `DS_Mono` (Regular). All saved.
- One place for fonts: `[/Script/DriftSignal.DSHUD]` in `DefaultGame.ini` (`DisplayFont`, `BodyFont`, `MonoFont`, and a typeface per style: `LogoTypeface` BlackItalic, `HeavyTypeface` Bold, `BodyTypeface` / `BodyLightTypeface` Regular, `MonoTypeface` Regular). `FDSHUDText` gained a Mono style and loads all three through one `FDSHUDFontSetup`.
- Styles: logo Exo 2 Black Italic; 5/5 count and the frequencies count Exo 2 Bold; menu lines, tagline, messages, FREQUENCIES, credits text Exo 2 Regular; the radio line, "LAST TRANSMISSION — LOCKED", key hints, credits byline and headings Share Tech Mono. The pause menu still uses the engine canvas font.
- Credits FONTS line: "Exo 2 · Share Tech Mono (SIL Open Font License)" in `DA_Credits` (MCP) and the C++ default.
- The TTFs are in `RawAssets/Fonts`; the OFL license texts are not there yet.
- Built: succeeded. Seen in PIE through MCP: the title with the new fonts (`Saved/MCPShots/fonts/01_title.png`). Not seen: the ending, 5/5, and credits screens in the new fonts.

## 2026-12-02 — Font licenses in the packaged build

- `RawAssets/Fonts/OFL-Exo2.txt` and `OFL-ShareTechMono.txt` added by the owner. `Tools/package_win64.bat` now copies them into `Licenses\` next to the exe (`%OUT%\Windows`, or `%OUT%` if that folder is missing) after a successful package, and stops with an error if the copy fails. Not run: the packaging script has still never been run.

## 2026-12-03 — Night freight street (owner reference)

- The street from the parking area to the pier ("Parking to pier", x = 0, y −55 to −193 m) now follows the owner's reference: left, a new loading dock (`Freight dock` building, `Freight dock ramp`, `Freight dock canopy`, kept 3 m off the road edge, nothing on the 14 m road) with a cool white lamp under the canopy that stutters now and then (`NF_DockLamp` spot light with the light function `M_DS_LampFlicker`, body `M_DS_LampFlickerFixture`, same flicker); right, a purple service window on Warehouse west (`NF_ServiceWindow`, `MI_DS_Neon_ServicePurple`, and a purple rect light onto the sidewalk and street).
- Sea view at the street end: a far quay and two crane silhouettes across the water (builder boxes `Far quay`, `Far crane A/B …`) with small warm lights (`NF_HarborLight*`, `NF_CraneLight*`, `MI_DS_Neon_HarborLight`).
- Readable right turn: a dark board on posts on the existing pier barrier at the street end with four glowing chevrons pointing right along the pier (`NF_Chevron*`, `MI_DS_Neon_Chevron`). The barrier line itself is unchanged, so the drift line through the T is not narrowed.
- Level actors are in the outliner folder `NightFreight`; the builder boxes are map data. All saved through MCP; no C++.
- Seen in PIE through MCP: an approach frame at y −78 m (dock, lamp, purple window and glow, sea, crane, chevrons) and a frame placed in the turn (chevrons, pier road to the right in the headlights) (`Saved/MCPShots/street/04_approach.png`, `07_in_turn.png`). The car was placed, not driven (`ds.Drive` did not move it after the teleport), and the in-turn camera looks along the old controller yaw. Not seen: the flicker in motion, the far lights after resizing to 1.6 m, cost on the RTX 3050 (two movable shadowless lights and one light function).
- Fix (owner report, 2026-12-03): the 14 far harbor and crane lights had been saved at the map origin, a glowing cube on the start road. Resizing them through MCP `set_actor_transform` with only a scale reset their location to (0, 0, 0); the first fix was made during PIE and was lost when the editor restarted unsaved. They are back across the water (each location read back after the move) and the map is saved.

## 2026-12-03 — Art review 01, round 1 (items 1, 2, 3, 7)

- Owner decisions: neon strips kept at 15% (`NeonBrightness` 0.6 → 0.09 on the Graybox builder; sign frames dim with them); street lamps warm white #FFE2B8; dry, matte ground; tire-mark decals listed only.
- Lamps: `DA_NightLook` lamp pool 110 cd, #FFE2B8, 12 m, cones 32/12 (was 180 cd, blue, 24 m, 55/8); dock lamp `SpotLight_0` 700 lm, warm, 10 m, 40/20; builder `LampHeadColor` warm. Exposure already fixed, unchanged.
- Ground: builder `RoadRoughness` 0.18 → 0.85, `GroundRoughness` 0.6 → 0.85; `DA_DistrictDressing` `WetMaxRoughness` 0.25 → 1.0, `GroundMaxRoughness` 0.30 → 1.0, `PuddlesPerPad` 3 → 0. Sea untouched.
- Moon: `DA_NightLook` `MoonRotation` (−45, 200) → (−30, 330), from the upper left of the start street; `MoonDirection` on `M_DS_NightSky` and `M_DS_Water` matched (−0.8365, 0.4830, 0.2588).
- All through MCP, no C++. Seen only in editor viewport and Simulate captures (`Saved/MCPShots/art-review-01/`), not in PIE or driving; fps not measured. Report: `Documentation/art-reviews/art-review-01-uygulama.md`.
- Fix (owner PIE shot): lamp pools were lost next to the headlights' ground spot (~10 m ahead, 4° down) and the moonlight; `DA_NightLook` `LampIntensityCandelas` 110 → 350, saved through MCP. Not seen in PIE.
- Fix (owner PIE shot, "every lamp looks a different way"): the Fab street light `Street_Light_A_05` has its pivot about 3.66 m off the pole (about 9 m at lamp height), but the dresser treated the pivot as the pole foot, so the visible poles stood about 9 m from the builder lamp points where the spot lights sit. New `UDSDistrictDressing::StreetLightPoleOffsetCm` (default 0, 365.8, 0 for that mesh) puts the pole foot on the lamp base. `StreetLightYawOffset` stays 90 (a test with −90 was reverted). Built with `Build.bat` (succeeded); not yet seen in the editor or PIE.

## 2026-12-03 — First packaged build

- `Tools/package_win64.bat` ran for the first time. The first full cook failed after about 19 minutes with UAT exit code 25: the editor-only `AllToolsets` plugin loads `GameFeatures` in the cook commandlet, which logs an Error when `GameFeatureData` has no asset manager rule. Added that rule to `Config/DefaultGame.ini` (scans the empty `/Game/Unused`). The next run succeeded: `D:\DriftSignal_Build\Windows`, 35 files, about 976 MB, font licenses copied. The packaged game was not started from the coding session.

## 2026-12-05 — Packaged build showed plain boxes and checkered walls

- Owner: in the packaged exe the district dressing was missing (checkered walls, orange signal column). The assets were in the pak. A Development package (`Tools/package_win64.bat Development`, new argument, output `D:\DriftSignal_Build_Dev`) logged the cause: pack materials drawn as instanced static meshes had no saved `bUsedWithInstancedStaticMeshes`, so the cooked game used the default (checkered) material. The editor sets that flag in memory without saving it.
- Flag set and saved through MCP on 30 parent materials: `M_Spec3d_ORM`, `M_OverviewFloor`, `M_StandardPBR` (Sayantan), `M_Wooden_Pallet`, and the 26 Megascans masters `M_MS_*` (not the decal ones). These packs are git-ignored, so the fix lives on this machine; a new machine needs it again. A second Development run no longer logged them.
- The other 14 (Containers, Freight container, Neon Signs, Vending Machine packs) are instances of the engine's glTF material `/InterchangeAssets/gltf/Substrate/M_GLTF`. Engine content was left alone: a copy `M_DS_GLTF` (in `/Game/DriftSignal/Materials`, in git) has the flag, and the 14 instances were reparented to it through MCP. Reparenting lives in the git-ignored packs.
- A third Development run (2026-12-05) logged no `usage flag` lines and no failed loads; the Graybox map loaded.
- `DA_SignalScan` was not cooked (reached only through a soft path in a C++ default), so signals fell back to class-default colors (the orange column). `/Game/DriftSignal` is now always cooked; it is in the new Shipping pak.
- `DSLook` and the district dresser no longer skip a load on `DoesPackageExist` in a cooked game, and log a warning when a load fails.
- Built: editor target succeeded. Packaged Development and Shipping (`D:\DriftSignal_Build`, 2026-12-05 00:39): both succeeded. After the glTF fix, Shipping was packaged again (2026-12-05 02:46, 0 errors). The Shipping exe was not started by the coding session; the Development exe was, and its log was clean.

## 2026-12-05 — Public archive

- History rewritten before the repository went public as `DriftSignal-Unreal`: Co-authored-by lines removed from commit messages, and the author/committer email replaced with the GitHub noreply address. Full pre-rewrite mirror backup kept locally.
- Added `README.md`: this is the Unreal Engine 5.8 + C++ prototype; the game moved to Godot after playtest feedback (https://github.com/yamurbby/DriftSignal); Fab/Megascans packs are not included for license reasons, so the project does not open in full without them.
