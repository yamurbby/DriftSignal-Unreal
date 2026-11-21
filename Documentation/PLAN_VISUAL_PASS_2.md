# Visual pass 2 — plan

Written 2026-11-21 from the owner's playtest notes and `Saved/PlaytestRefs/2026-11-21/ref_01..08.png`.
Work order: Stage A, then B, then C. Stop after each stage for the owner's OK.
Each stage ends with before/after shots from the same points (`Saved/MCPShots/pass2/<stage>/before|after`), FPS chart numbers (GPU / game thread), map save, CHANGELOG + DEVELOPMENT_LOG, commit, push.

Budget for every item: RTX 3050 4 GB, 1080p 60 FPS at Medium, Lumen and ray tracing off, dynamic lights limited (lamp pool 4 / 8 / 12 plus moon plus 2 headlights).

## Reference shots → items

| Ref | What it shows | Items |
| --- | --- | --- |
| ref_01 | Blue light column and ring over a pad, sharp road/ground edge, purple horizon | 10, 3, 13 |
| ref_02 | Container stacks, large bright moon, car as a dark silhouette, ground neon line | 1, 5, 13, 12 |
| ref_03 | Diagonal cloud seam, hard white lamp spot on the ground, purple radio panel, map edge | 13, 16, 15, 7 |
| ref_04 | Barrels dropped on a pad edge, a sharp wet patch next to dry ground | 1, 3 |
| ref_05 | Purple radio panel over the car, dark warehouse street | 15, 6 |
| ref_06 | Many lamps in a row, white light pools, wet/dry patches, flat edge of the world | 2, 16, 3, 7 |
| ref_07 | Triangle-shaped seam in the clouds, sharp wet patch, no curb, edge of the map | 13, 3, 8, 7 |
| ref_08 | Hill road pillars seen from below, streaked stars (motion blur), car blown out white under a lamp | 9, 14, 12 |

Item 17 (logo-like dark shape on a warehouse wall at ~2:10 of the video) has no matching ref; it is checked in the editor (first suspect: a puddle decal projecting onto a wall next to a pad).

## Stage A — quick wins (11, 12, 13, 14, 15, 16, 17, 2)

| # | What | Assets | C++ |
| --- | --- | --- | --- |
| 11 | Headlights: the two `Headlight_L/R` spot lights already on `BP_DS_SportsCar` are hidden, shadowed, splayed ±30-40°. Make them visible, no shadows, candelas, ~40 m reach, aimed forward and slightly down, cool white. Tail and head glass glow through a new `MI_DS_CarChassis_Lit` (child of `M_SportsCarChasis`, `EmissivePower` > 0). | BP component values, new MI | No |
| 12 | Paint a little lighter and more metallic (`MI_DS_CarBody_Gunmetal`). Add a weak, shadowless fill light on the chase camera arm so the car never goes fully black; values set on the BP. | MI, BP | Yes: `ADSVehiclePawn` creates the fill light component (defaults off; BP sets values) |
| 13 | Sky: clouds switch from a planar projection (non-tiling texture → straight seams) to the lat-long mapping `T_Sky_Clouds_M` is made for, panning only around the horizon. Less purple, more navy-black. Moon disk smaller and dimmer, smaller halo; bloom lowered in `DA_NightLook`. | `M_DS_NightSky`, `DA_NightLook` | No |
| 14 | Motion blur off: project `r.DefaultFeature.MotionBlur=False` (Rendering settings, `DefaultEngine.ini`). | Config | No |
| 15 | Radio panel: smaller, semi-transparent, navy + blue instead of purple; outside a signal zone it is hidden or very faint. Panel size, colors, and alphas move to `ADSHUD` config properties (`DefaultGame.ini`). | Config | Yes: `ADSHUD` |
| 16 | Lamp light: bluish, softer (wide inner/outer cone falloff), lower intensity. | `DA_NightLook` | No |
| 17 | Find the dark shape; remove it if it is a logo, brand, or skull-like decal/mesh. | Dressing / map | Maybe (if it comes from the dresser) |
| 2 | Lamps: fewer (`LampSpacingMeters` up on the builder), placed regularly along roads and pad edges. Bulbs always glow: the street light's `Light` slot gets an emissive MI. Real light only near the camera, faded in and out over time instead of popping. Model: `Street_Light_A_05` from the Free Street Lights pack already in the project (single curved arm, 1,266 triangles) instead of the double-arm `A_01`. | `DA_DistrictDressing`, builder values, new `MI_DS_LampBulb` | Yes: `UDSLampLightPool` time fade, `UDSDistrictDresser` bulb slot, `ADSGrayboxBuilder` pad-edge lamps |

## Stage B — world (3, 8, 7, 1, 4, 6, 9, 5)

| # | What | Assets | C++ |
| --- | --- | --- | --- |
| 3 | One wetness everywhere: road, pad, and ground surfaces share one damp roughness; puddles only at curbs, low corners, and under lamps, never mid-road. Road/ground seams softened by the curb (8) and closer base tints. | Dressing values | Yes: ground roughness field, puddle rules in the dresser |
| 8 | Curbs: 15 cm raised concrete curbs along both edges of ground roads, gaps at junctions and pad entries. | Builder `Curb` part, Megascans concrete | Yes: builder |
| 7 | Edges: water plane past the pier (south), Jersey barriers / concrete wall on the other sides, invisible blocking walls, flat skyline cards with lit windows on the horizon. | `Jersey_Barrier` (in project), new `M_DS_SkylineCard` | Yes: builder boundary section |
| 1 | Props: containers only in yard rows along fences/walls, aligned; barrels in small groups next to warehouse doors, on pallets, or against walls. No props on open pad areas. | Existing container, barrel, pallet meshes | Yes: dresser placement rules |
| 4 | Neon signs on buildings. First the ready packs in `Content/Fab`: `Neon_Signs` (Aroba), `Cyberpunk_animated_japanese_LED_neon_sign` (YD Visual), `Vending_Machine_2_LOWPOLY`. Close-up MCP captures of each, read every text (Japanese and Chinese included) and report the meaning in Turkish. Anything with a real brand, logo, or unsuitable meaning is not used. Suitable ones are placed; `Neon_Signs` 4K textures are capped to 1K-2K. If they are not enough, our own signs with invented short names ("DOCK 3", "HALL 05", "88.4 FM", "STATIC"...) as text render with an emissive neon material. Mostly electric blue, a few soft pink/violet; salmon, peach, and warm pink are allowed as rare accents (see the color rule below). `ASSET_REGISTRY.md` status updated for all three packs. | Fab packs above, new `M_DS_NeonText` if needed | Yes: builder/dresser sign list |
| 6 | Warehouse street: entrance lights, a lamp over every door, guiding neon strips at ground level toward the exits. | Emissive parts (no extra dynamic lights) | Yes: builder |
| 9 | Hill top: viewpoint at the end of the ramp — barrier, two neon signs, a bench-like block, angled toward the sea and the skyline. | Jersey barrier, neon | Yes/MCP: builder data or placed actors |
| 5 | Balance: move or add warehouses, container stacks, a crane silhouette, and a parking lot so each zone mixes them; pads stay open, signals and road links unchanged. | Builder box arrays (data in the map), Factory Pack | Mostly data through MCP; crane from boxes if no mesh |

## Stage C — Signal mechanic (10)

| What | C++ |
| --- | --- |
| Remove the floating ring and the tall beam. Far away: a small blinking antenna light on a short mast at each signal. Entering the zone: static as now, plus a "E — SCAN" hint. Pressing E (new Enhanced Input action, keyboard): nearby lamps and neon light up in sequence, a soft ground boundary fades in, the target band appears on the HUD. Locking still needs the drift. A locked zone stays lit. Times, colors, and radius in `UDSSignalData` (or a new scan settings asset). | Yes: `ADSSignalZone`, `ADriftSignalPlayerController` (input), `ADSHUD`, signal data asset |

## Color rule (updated 2026-11-21)

- Signal orange (saturated, bright orange, the beacon/ring color) is used only by signals.
- City neon is mostly electric blue, with some soft pink/violet.
- Salmon, peach, and warm pink neon are allowed as accents: clearly pinker and paler than signal orange, few in number, never near a signal zone.

## Fab packs

Stage A and B use only packs already in the project. If a better lamp, crane, or fence is needed, the owner is asked first (license check, `ASSET_REGISTRY.md`, `.gitignore` line).
