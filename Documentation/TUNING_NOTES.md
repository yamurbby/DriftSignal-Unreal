# Drift Tuning Notes (telemetry-based)

Telemetry: `Saved/Telemetry/drift_<timestamp>.csv` (ds.Telemetry 1). Analyzed offline after each session.

## Session 1 — 2026-11-17 22:53 (v4, 123 s)
- Handbrake did NOT start slides: 100 km/h, full steer + handbrake → slip ~3°, car just braked straight (~55 km/h/s).
- Only drifts came from throttle + steer (13–27°), all recovered to grip.
- Assist never fired (target 32° > max slip 27°).
- Most "SPIN" = wall hits / stopping and reversing; slip noise at ~0 km/h.
- Fixes requested: handbrake rear-grip reduction + yaw kick, assist target 18°, slip forced to 0 below 5 km/h (v5).

## Session 2 — 23:08 (v5, 101 s)
- Handbrake now initiates: 11 drifts, slip 35–89°, MID/DEEP reachable.
- 5 of 11 ended in SPIN (over-rotation). Player holds handbrake for the whole drift (hb = 1.0).
- Speed collapses ~60 → 25 km/h in 0.8 s; "clean" exits were really speed dying below the 22 km/h exit.
- Assist saturated at Max Yaw Accel 2.5.

## Session 3 — 23:16 (v5, 76 s) — data asset changes only
Changes: Handbrake Strength 1 → 0.3, Assist Strength 0.35 → 0.6, Max Yaw Accel 2.5 → 5, Yaw Damping 3 → 5.
- 14 drifts, **12 back to grip, 2 SPIN (86%)** — meets the M1 "4 of 5" bar for start/recover.
- Still holding handbrake through the drift (hb 0.86–1.0) — keyboard players naturally hold it.
- **Main remaining problem: drifts are short (0.3–1.1 s).** Speed still drops ~65 → 24 km/h in ~1 s even at full throttle, so the drift ends when speed passes the 22 km/h exit. Signal Lock needs drifts held for several seconds.

## Next (M1 finish)
1. Handbrake should be a *trigger*, not a sustained state: limit rear-grip reduction to a short window (e.g. 0.3–0.5 s) even if held, then let throttle sustain the slide.
2. Preserve momentum while drifting: reduce drag/brake effect during DRIFT (e.g. small forward assist force or lower rear lateral friction loss), target: a 60 km/h entry holds a 25–45° drift for 3+ s with full throttle.
3. Re-test with telemetry; success = median drift duration ≥ 2.5 s, ≥ 80% clean exits.

## Session 4 — 23:32 (v6)
- Speed retention works: 117 → 113 km/h.
- Drifts still last about 0.6 s. Slip peaks at 35–40° during the 0.4 s handbrake window, then rear grip returns and the assist pulls slip down toward the target, so the car straightens while steer stays held.

## Session 5 — 23:44 (v7)
- Median drift 2.4 s (was 0.6 s). Longest 4.2 s.
- 10 drifts, 1 spin.
- Angle hold and sustained rear grip keep a keyboard slide up. Median is just under the 2.5 s target.
