# Audio plan (fal.ai)

Owner decision 2026-11-25: generate music and voice on fal.ai with the owner's account (game-jam credits, expiring within 30 days).
License: each model page shows fal's "Commercial use" label. fal's terms do not state output ownership. That is fine for the gift build. Before a paid itch.io release, get written confirmation from fal support. Every file goes into `ASSET_REGISTRY.md` with model, date, prompt, and seed.

## Music: one track, split into layers

1. **Main track.** Model: CassetteAI music-generator (WAV 44.1 kHz). Duration 120 s.
   Prompt: "Instrumental night drive synthwave, 92 BPM, A minor, warm analog pads, deep sub bass, soft gated drums, sparse lonely electric piano motif, distant radio static texture, cinematic, no vocals, steady tempo throughout, seamless loop."
2. **Layers.** Run Demucs (`fal-ai/demucs`, model `htdemucs_6s`, output wav) on the main track. That gives drums, bass, piano, guitar, and other stems.
3. **Layer order in game.** The guitar stem came out nearly silent and was dropped, which leaves 4 stems, one for each of the 4 regular signals:
   - 0 locks: no music, only radio static.
   - 1 lock: `other` (pads and texture).
   - 2 locks: + `bass`.
   - 3 locks: + `drums`.
   - 4 locks: + `piano`, the full mix.
   - LAST TRANSMISSION: its voice line plays over the full mix (ducked), then the ending screen.

## Signal fragments (clear audio on lock)

Four short spoken lines. Model: ElevenLabs TTS multilingual v2, calm low voice. A radio filter is applied in-engine or after generation.

| Signal | Line (draft, owner may rewrite) |
|---|---|
| First Contact (DEEP) | "...is anyone out there? This is the night shift, still listening." |
| Harbor Static (MID) | "The harbor lights never go out. They just wait for someone to turn." |
| Concrete Echo (SHALLOW) | "Every corner here remembers a car. Every turn leaves a signal." |
| Switchback (DEEP) | "Up on the hill the city looks quiet. It never is." |

## LAST TRANSMISSION

Owner decision 2026-11-25: no personal message. Both the gift and the public build use the same line, which answers First Contact's "night shift":

> "If you can hear this, the night shift is over. You found every voice I left in this city. The signal was never in the radio. It was in the way you drove."

It stays swappable through the signal data.

## Static

It stays procedural (`UDSProceduralRadio`) unless the owner wants a recorded one.

## Generated 2026-11-25 (fal.ai, owner's account)

Downloaded 2026-11-25 to `RawAudio/`: the main track, stems other, bass, drums and piano, and the five voice lines. File names and measurements are in `ASSET_REGISTRY.md`. Not downloaded: the vocals stem. Deleted after download: the guitar stem, nearly silent. The URLs below are fal's hosted outputs.

| File | Model | Source | Size |
|---|---|---|---|
| main track, 120 s | CassetteAI music-generator, prompt above | https://v3b.fal.media/files/b/0ab3e750/0HjhqZtRQpv5CleSR0-1I_generated.wav | 20.2 MB |
| stem: other (pads) | Demucs htdemucs_6s, wav | https://v3b.fal.media/files/b/0ab3e759/LdQuuEhhFsgiKC43Ht2_p_other.wav | 20.2 MB |
| stem: bass | Demucs | https://v3b.fal.media/files/b/0ab3e759/o-r0YC3unSvjaiJy99qz-_bass.wav | 20.2 MB |
| stem: drums | Demucs | https://v3b.fal.media/files/b/0ab3e759/kOvx2kZTdSWWs-MRHMvS8_drums.wav | 20.2 MB |
| stem: piano | Demucs | https://v3b.fal.media/files/b/0ab3e759/zyGDN8ZRplp_MVl5i85mB_piano.wav | 20.2 MB |
| stem: guitar | Demucs | https://v3b.fal.media/files/b/0ab3e759/AvDFa4D8iwwEtUKPdqfUQ_guitar.wav | 20.2 MB |
| stem: vocals (expected near silent) | Demucs | https://v3b.fal.media/files/b/0ab3e759/zZA-S4sVrt-WsIb3OA9ut_vocals.wav | 20.2 MB |
| First Contact line | ElevenLabs TTS multilingual v2, voice Brian, stability 0.5, similarity 0.75 | https://v3b.fal.media/files/b/0ab3e75f/vkx-zBZ_mHi9FMywSWOjr_output.mp3 | 60 KB |
| Harbor Static line | same | https://v3b.fal.media/files/b/0ab3e760/hHLS5krhl4IHQ3hfx4-Rb_output.mp3 | 58 KB |
| Concrete Echo line | same | https://v3b.fal.media/files/b/0ab3e762/r_H5WrzNGLXUB7q4cjMkw_output.mp3 | 55 KB |
| Switchback line | same | https://v3b.fal.media/files/b/0ab3e763/JZ-8DQheKTWOD3hqQF91A_output.mp3 | 44 KB |
| LAST TRANSMISSION line, 8 s | same | https://v3b.fal.media/files/b/0ab3e902/vhsBwWymoejRO7kpq87rG_output.mp3 | 142 KB |

Cost, approximate, from the fal price lines: music $0.04, Demucs about $0.08, TTS about $0.04. The TTS figure includes two runs with streaming on, which store no file. Claude has not heard any of it.
