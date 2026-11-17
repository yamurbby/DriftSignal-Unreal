# Cursor — Day 1 Prompt (paste into Cursor Agent)

Paste PROMPT 1 first. Only paste the next prompt after the previous one is finished, built and committed.

---

## PROMPT 1 — Inspect & foundation (Milestone M0)

You are the lead gameplay programmer for DRIFT//SIGNAL. First read `CLAUDE.md` and everything in `Documentation/`. Follow CLAUDE.md strictly, especially: do not invent Unreal APIs, never claim a build/test happened if it didn't, small steps.

This folder is a freshly created Unreal Engine 5 C++ project named `DriftSignal`, made from the Vehicle template.

Do the following, then stop and report:
1. Inspect the environment: installed Unreal Engine version (from the .uproject `EngineAssociation` and the engine install), Visual Studio / MSVC toolchain, Git and Git LFS versions. Report what you find; if something is missing, tell me exactly what to install and stop.
2. Inspect the project: list the existing C++ classes, the vehicle pawn class the template generated, the `Build.cs` dependencies, enabled plugins in the .uproject, and the existing Input Actions / Mapping Contexts in Content (by file name).
3. Set up source control: `.gitignore` and `.gitattributes` (LFS) already exist in the project root — review them, fix only if something is wrong for UE 5.8. Then `git init`, `git lfs install`, and make the first commit. Confirm with `git status` that Binaries/Intermediate/Saved/DerivedDataCache are not tracked and that .uasset files go through LFS (`git lfs ls-files`).
4. Create `Documentation/TECHNICAL_ARCHITECTURE.md` (short: what exists now + the planned classes from CLAUDE.md), `Documentation/CHANGELOG.md`, `Documentation/DEVELOPMENT_LOG.md`, `Documentation/ASSET_REGISTRY.md` (table header only).
5. Tell me the exact steps to build the project (in the editor or from the command line) so I can confirm it compiles. Do not say it compiles until I confirm.

Acceptance for this step: repo committed, docs created, I have built the project and the template car drives in the template map.

---

## PROMPT 2 — Vehicle pawn + tuning data asset (start of M1)

Read CLAUDE.md again. Based on what you found in Prompt 1:
1. Create `ADSVehiclePawn` deriving from the template's vehicle pawn class (or from the Chaos wheeled vehicle pawn if that is cleaner — explain your choice). It must keep all current driving behavior working.
2. Create `UDSVehicleTuning` (UPrimaryDataAsset) with: steering ramp up/down speed, handbrake settings, drift assist strength (0–1), and the three drift bands (SHALLOW/MID/DEEP) as min/max angle in degrees. Defaults are placeholders; document them.
3. Add keyboard steering smoothing driven by the tuning asset (the raw digital input ramps toward target instead of snapping).
4. Verify every engine API you use exists in the installed engine headers; list the headers you checked.
5. Tell me the editor steps: create a Blueprint child of `ADSVehiclePawn`, copy the template car's mesh/wheel/movement settings into it, create a `DA_Tuning_Default` asset, assign it, set it as the default pawn.

Acceptance: car still drives; steering on keyboard feels smoother; values change when I edit the data asset without recompiling.

---

## PROMPT 3 — Drift detection (M1)

1. Create `UDSDriftComponent`: each tick compute vehicle slip angle (angle between forward vector and velocity on the ground plane), speed, `bIsDrifting` (thresholds from tuning, with a small hysteresis so it doesn't flicker), and current band (None/SHALLOW/MID/DEEP). Broadcast delegates on drift start/end and band change.
2. Add a temporary on-screen debug readout (debug text, not final UI) showing angle, speed, drifting, band. Toggle with a console variable or a key.
3. No assist yet, no scoring.

Acceptance: driving in a circle with handbrake shows sensible angles; band changes match what I see.

---

## PROMPT 4 — Drift assist v1 (M1)

1. Create `UDSDriftAssistComponent` that, while drifting, gently helps keep the car in a controllable slide on keyboard: e.g. counter-steer assistance and/or yaw-rate damping, scaled by `DriftAssistStrength`. Use only Chaos/physics APIs you have verified in the headers.
2. Explain the approach in DEVELOPMENT_LOG.md and list the tuning knobs.
3. Give me a 5-minute test procedure (figure-8 around two cones) and what to tweak if the car spins out vs. won't slide.

Acceptance: on keyboard I can start, hold and recover a drift in ~4 of 5 attempts.

---

## End of day
Ask Cursor: "Update CHANGELOG.md and DEVELOPMENT_LOG.md with everything done today, what is NOT finished, known issues, and the next step. Commit and push."
Then push to a GitHub repo (private for now) so Claude Code can continue.
