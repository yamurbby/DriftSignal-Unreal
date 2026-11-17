# DRIFT//SIGNAL — Concept Review (Task A + Task B) and Proposed GDD Structure

Status: approved direction, 2026-11-17 (Signal Lock accepted). GDD not written yet.

---

## Task A — Concept Evaluation

### What is interesting
- **"Drifting is how you talk to the world."** This is the only line in the brief that no competitor owns. Everything else should serve it.
- Exploration + radio mystery inside a *drift* game. Drift games are almost always score/competition loops; a quiet, curious, exploratory drift game is an under-served mood.
- A UI language built from radio/telemetry/waveforms instead of a speedometer + score popup.

### What is generic
- Night-time Japanese-inspired city with neon and wet asphalt (JDM, Inertial Drift, CarX, NFS all live here).
- Drift Score + Combo Multiplier + Near-Miss Bonus HUD — this is the default of every drift game.
- Garage / customization / multiple car classes / highway district — expected open-world racer checklist.
- "Forza Horizon visual quality" — not a differentiator, and not achievable for a solo student on a laptop.
- A soundtrack that gets more intense with speed — adaptive music is an old, common technique.

### Strongest differentiator: SIGNAL LOCK
Merge Pillar B (soundtrack), C (trails) and D (radio) into ONE mechanic instead of three separate features:

- Hidden transmissions sit at places in the city. Near one, the radio shows static and a target waveform.
- **Your drift is the tuning dial.** Drift angle ≈ frequency, smoothness ≈ signal clarity, held duration ≈ lock progress.
- Hold a clean drift in the right band → static clears, a voice / music stem / story fragment comes through. Sloppy drift → static returns.
- A locked signal leaves a **trail** at that spot (the "every turn leaves a signal" tagline becomes literal) and **adds a layer** to the city's music.

Result: the "score" is not points, it is *how clearly you can hear the city*. Skill = clarity. One sentence players can remember: *"the game where you tune the radio by drifting."*

### Ideas to reconsider
- **Drift Score / Combo / Near-Miss / Precision Bonus** → replace with one Clarity value (0–100%) that feeds Signal Lock. Optional points mode later only if playtests ask for it.
- **"Realistic like Forza"** → *stylized realism*: realistic lighting and materials, restrained palette, fog, strong silhouettes. Hides asset quality gaps and runs on a laptop.
- **Persistent tire marks everywhere** → only Signal trails are persistent; normal skid marks fade.
- **Six districts** → one compact district with two moods.

### What to remove (to protect the core)
- Garage, customization, tuning UI, multiple vehicles, vehicle selection architecture.
- Highway district, PCG, World Partition.
- Replay system.
- Characters / mocap / iClone / Rokoko (voices over radio are enough).
- Using four different AI 3D tools: pick ONE for the car, test once, move on.

### Practical note (gift + portfolio)
- The final frequency ("LAST TRANSMISSION") is a personal message in the gift build and a neutral story ending in the portfolio build. Same system, different data asset.
- Unreal project/module name: `DriftSignal` (no slashes).

---

## Task B — Originality Research (quick pass, not exhaustive)

| Title | What it owns | Overlap with us | How we differ |
|---|---|---|---|
| Inertial Drift (Level 91, 2020) | Twin-stick drift: right stick directly controls drift angle. 90s retro-future arcade. | Arcade drift feel, stylized night look. | Our hook is what the drift *does* (tunes signals), not how it's input. |
| JDM: Japanese Drift Master (Gaming Factory, 2025) | Open-world Japan, licensed cars, manga-page story, tuning, simcade physics. | Japanese setting, open world, story, drift. | No customization/licensed cars; story through radio; much smaller world. |
| CarX Drift Racing Online | Online drift sessions, tuning depth, competitive scoring. | Drift scoring, physics focus. | No multiplayer, no score-chasing loop. |
| Forza Horizon / Need for Speed | Open-world racing, radio stations, police, huge car lists. | Radio, night city, open driving. | Radio is a *mechanic*, not a playlist. |
| Pacific Drive (Ironwood, 2024) | Atmospheric driving, story largely via radio voices, survival/crafting. | Radio voices + driving + exploration. Closest in mood. | Not survival; drift *skill* unlocks the radio. |
| Radiolight (2025) | Tuning frequencies to uncover messages (on foot). | Frequency tuning as discovery. | Tuning through car motion, not a UI dial. |
| Adaptive music in general (Porsche "Soundtrack My Life", many games) | Music reacting to speed / acceleration / forces. | Pillar B as written. | Only ours when layers are *earned* by locking signals. |

**Conclusion:** Each pillar exists somewhere. A quick search found no game where drift angle/quality is the radio tuning input — "not found yet", not "original". Deeper check needed before claiming it publicly.

---

## Proposed GDD Structure

1. High Concept — one paragraph + one-sentence hook (Signal Lock)
2. Design Pillars — Feel (driving), Listen (Signal Lock), Discover (city & transmissions)
3. Core Loop — Drive → hear static → drift to tune → lock signal → trail + music layer + fragment → next signal
4. Player Experience Goals
5. Driving Model — RWD, weight transfer, handbrake, counter-steer, assist levels (data-driven)
6. Drift Model — drift detection, Clarity, failure/recovery
7. Signal Lock System — 3 bands (keyboard), lock rules, difficulty, feedback
8. Soundtrack System — base bed + stems unlocked by signals
9. Radio & Narrative — transmission types, tone, LAST TRANSMISSION
10. World — one district, two moods (port/industrial + hillside road)
11. Progression — signals found = progression
12. UI & Visual Identity — color/type/motion rules, waveform HUD, menu labels
13. Audio Direction
14. Scope — MVP / Nice-to-have / Cut list
15. Future Expansion
