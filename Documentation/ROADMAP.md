# DRIFT//SIGNAL — Roadmap to Gift Build (deadline 10 Dec 2026)

Decisions (2026-11-17):
- Core mechanic: **Signal Lock** approved (drift = radio tuner; Clarity replaces points).
- Deadline: playable gift build by **10 Dec 2026** (~23 days). Internal target: 8 Dec, 2 days buffer.
- Player input: **keyboard** (no gamepad). Target machine: **Monster Abra A5** (exact version TBD — the A5 line ranges from GTX 1050 to RTX 3060; most recent versions use RTX 3050 4GB). Plan for RTX 3050 4GB laptop GPU until the version is known.
- Engine: **Unreal Engine 5.8**, project at `D:\DriftSignal` (C++, Vehicle template). Compiler: Visual Studio Community 2026.
- Car: Vehicle template car for now (a Sketchfab NFS-ripped R34 was rejected for licensing reasons).
- Tools: Cursor for day 1 (skeleton), Claude Code afterwards.

## Keyboard consequences (design)
- Keyboard steering/throttle are digital (on/off). Precise continuous drift angle is hard.
- So Signal Lock uses **3 wide frequency bands** (SHALLOW / MID / DEEP drift angle) instead of a continuous dial. Each signal asks for one band; Clarity = time held inside band without spinning out.
- Steering input gets smoothing/ramp in Enhanced Input or the assist component; drift assist is stronger by default.

## Performance targets (until hardware confirmed)
- 1080p, 60 fps target on RTX 3050 4GB laptop; 4 GB VRAM budget is the main limit.
- Default: no Lumen / no hardware ray tracing; emissive materials + a limited number of dynamic lights + fog for the night look. Re-evaluate after measuring on the real machine.
- Textures mostly 1K–2K; small map, no World Partition / PCG.

## Milestones

### M0 — Foundation (Nov 17–18, Cursor day)
- C++ project `DriftSignal` from the Vehicle template (created).
- Git + Git LFS, proper .gitignore (Binaries, Intermediate, Saved, DerivedDataCache).
- Enhanced Input keyboard mapping (WASD/arrows, Space = handbrake).
- CLAUDE.md + this roadmap in repo.
- **Accept:** template car drives in a test map; project builds from a clean clone.

### M1 — Driving & drift feel (Nov 19–25)
- Vehicle Data Asset (tuning values), DriftAssist component (C++), follow camera tuned for drifting.
- Tire smoke + fading skid marks (basic).
- **Accept:** on keyboard, can start, hold and recover a drift in a figure-8 test area; recovers without spinning in ~4 of 5 attempts.

### M2 — Signal Lock prototype (Nov 26–Dec 1) ← the game's identity
- One signal zone: static audio near it, target band shown on a waveform HUD.
- Clarity calculation from drift angle band + duration; crossfade static → clear transmission.
- On lock: persistent signal trail at that spot + one music stem added.
- **Accept:** a person who has never seen it locks a signal within 2 minutes with only a one-line hint.

### M3 — World & content (Dec 2–5)
- Graybox → simple dressed district: port/industrial loop + one hillside road.
- 4–5 signals, each a voice fragment or music stem; final **LAST TRANSMISSION** = personal birthday message (gift build).
- Night lighting pass with the color rules (deep purple / electric blue / signal orange as accent only).
- **Accept:** full playthrough (find all signals → last transmission) in ~15–25 minutes.

### M4 — Look, menu, package (Dec 6–8)
- Car look — **decision gate on Dec 5:** if M1–M3 are on time, try ONE license-clean car body (Blender cleanup, wheel bones). Otherwise keep template car with custom paint/material.
- Minimal menu (TUNE IN / FREQUENCIES / quit), basic graphics preset.
- Package Windows build; test on the Abra A5 (or a similar machine).
- **Accept:** packaged .exe runs start-to-finish on the target laptop at stable frame rate.

### Buffer (Dec 9–10)
Bug fixes only. No new features.

## Open list (updated 2026-11-25)

The owner played the whole game on 2026-11-25 and liked it. Each item is still to be done; none is started.

From the owner:
1. **Sea.** *Done 2026-11-25: the sea is 1.5 m below the pier with procedural waves; owner to judge the look.* The car can fall into the sea, and the water reads as a flat blue road. It needs a water look (a moving, reflective surface and a visible shoreline or edge) and a way back out (see 4).
2. **Respawn when the car flips over.** *Done 2026-11-25 (UDSRecoveryComponent).* After a few seconds upside down, the car goes back onto the nearest road on its wheels. Same mechanism as the water case in 4; the owner asked for this one too.
3. **Minimap bottom left, speed top right.** *Done 2026-11-25; replaced the same day by the owner spec: sonar map bottom left, radio dial bottom right (`DA_HUD`).* Canvas HUD like the radio panel, colors from the HUD config. Minimap: the district outline from above, the car as an arrow, signals as dots (open signals whitish blue, locked ones electric blue).

Claude's suggestions, owner to decide:

4. **Out of the water / back on the wheels.** *Done 2026-11-25: falling into the sea respawns; R and Backspace respawn.* Respawn on the nearest road automatically when the car is in the water, with the same code as the flip respawn in 2, plus a player key. The dev-only `ds.Respawn` already finds the road point.
5. **Packaging and a test on the Abra A5.** `Tools/package_win64.bat` has never been run. *Owner decision 2026-11-30: package last, after the features and polish; the project is no longer run against the gift deadline.*
6. **Skid marks and tire smoke** while drifting, light enough for the RTX 3050. *Skid marks done 2026-11-30 (UDSSkidMarkComponent, DA_DriftFX). Tire smoke done 2026-11-30 (UDSTireSmokeComponent, M_DS_Smoke); owner to judge the amount in play.*
7. *Owner 2026-12-02: sounded fine, nothing remembered as wrong; no change. Reopen if something comes up in a later play.* **Audio mix pass** after the owner listens: music, static and voice levels; whether the 120 s loop is heard; the car's own engine sound, which has not been checked.
8. *Done 2026-12-02: title and TUNE IN fade in from black, music fades out under the ending. Built; not seen in PIE.* **Start and ending polish.** A short fade-in from the title, and the music fading out under the ending screen.
9. *Done 2026-12-02: CREDITS on the title, and after the ending (`CreditsLines` in `DefaultGame.ini`). Built; not seen in PIE.* **Credits screen** for the public build: audio models, Fab packs, template car.

Owner playtest notes, 2026-11-30 (10–12 confirmed fine by the owner in play, 2026-12-02):

10. **Smoke does not come out while drifting, only after hitting something.** *Changed 2026-12-01: telemetry showed all 12 drifts detected at 60–190 km/h, so the puffs were made but fell behind the chase camera. Puffs now keep 90% of the car speed with drag 0.5. Built; not seen in a drive yet.* To check: the emit test (`UDSDriftComponent::bIsDrifting` plus rear wheel `bInContact`, above `SmokeMinSpeedKmh` 20) against the telemetry of a real drift. Consider emitting on wheel slip/skid (`FWheelStatus::bIsSkidding`, `SlipMagnitude`) as well.
11. **The sea does not move or look wavy.** *Changed 2026-12-01: `M_DS_Water` was applied. Waves raised (strength 3, speed 1.2). An emissive node was added: moon glints, which never land on this sea because the moon is over land, wave crests (0.3), and a grazing sheen (0.12). From the hill the sea reads lighter but still as a band; the owner should judge it in motion.* *Root cause found 2026-12-01: the map's `Outer apron` covered the sea out to y −750 m, and the skyline cards stood on it. The apron now ends at the pier edge and the skyline stays north; from the pier the sea now shows waves to the horizon.* To check in PIE: whether `M_DS_Water` reached the `Sea` box (the builder MID may be on the fallback material), and whether `WaveStrength`/`WaveSpeed` are visible from the pier. The waves may be too small, or faded out by the distance term.
12. **The signal column stands at the zone's rim, not its center.** *Changed 2026-12-01: `bColumnAtCenter` (default on) in `UDSSignalScanSettings`. Built; not seen in PIE.* Drivers aim at it and end up drifting at the edge of the zone. Move the column (or add an option for it) to the zone center; today it sits `AntennaInsetMeters` inside the boundary.

13. **Sea horizon still blinks a little (owner, 2026-11-30, low priority).** The SSR roughness change removed the drops I could measure in the same hill view (355 frames steady). The owner still sees a mild blink. Next step: a new short recording made after the fix, measured frame by frame, to find which band and which view it is.

## After the gift
Public build (neutral ending, credits, license-clean assets) on itch.io + GitHub repo + 30–60 s gameplay video for the portfolio.

## Cut for the gift build (possible post-gift / portfolio v2)
Garage, customization, multiple cars, highway, replay, save system beyond "signals found", points mode, characters/mocap.

## Top risks
1. Chaos Vehicle drift feel on keyboard takes longer than planned → M1 can borrow 2 days from M3 content.
2. Exams / school load → keep each work session to one small, buildable feature.
3. Car mesh → Chaos vehicle setup is a time sink → decision gate, template car fallback.
4. Audio licensing → only use WeLoveIndies tracks whose license allows it; voice lines can be self-recorded.

## Status log
- **2026-11-17 (day 1, Cursor):** M0 done (git + LFS, docs). M1 mostly done: `ADSVehiclePawn` (child of template sports car), `UDSVehicleTuning` data asset, `UDSDriftComponent` (slip/bands/SPIN), handbrake drift trigger, speed retention, keyboard drift angle controller (steer selects DEEP/MID/SHALLOW), CSV telemetry (`Saved/Telemetry`). Best drift 5.4 s. Remaining M1: final tuning pass (see TUNING_NOTES.md). Repo pushed: github.com/yamurbby/DriftSignal (private), commit a1efea8.
- Next: finish M1 tuning → start M2 (Signal Lock prototype).
