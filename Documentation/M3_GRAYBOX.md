# M3 graybox district

`ADSGrayboxBuilder` builds this from instanced engine cubes. The actor origin is the spawn point on the First Contact pad. Array values are meters. X is east, Y is north, Z is up. One Unreal unit is one centimetre; the builder multiplies by 100.

## Layout (pad layout, 2026-11-18)

Rule: every signal sits on a flat, open drift pad. Roads only connect pads. Each ring has at least 10 m to every pad edge.

The `summary_20261118_181117.txt` playtest showed why. Concrete Echo sat on a 16 m warehouse street; the car spent 30 s inside at a 9 km/h median, mostly SPIN against walls. Switchback sat on a 12 m sloped hill road; the car never drifted there. First Contact, on an open slab, locked.

Top view, drawn to scale from the default arrays (one character is 7 m east, one row is 14 m north; north is up).
`+` pad edge, `o` signal ring, `S` spawn, `.` road, `/` hill leg, `#` warehouse, `c` containers, `~` water.

```
       +++++++++++++
       +  oooooo   +
       +SUMMIT  oo +////////////////////////++++++++++++++
       + o       o +////////////////////////+  oooooooo  +
       + oo     oo +////////////////////////+ oo      oo +
       +  oooooo   +                        +SWITCHBACKoo+
       +++++++++++++++++++++////////////////+ oo       o +
                    +      +////////////////+  ooo  ooo  +
                    +HAIRPIN1               ++++++++++++++         ..............................
                    +      +////////////////////////////++++++     ...+++++++++++++..............
                    +      +////////////////////////////+BASE+     ...+           +cccccccccc....
             .......++++++++............................+    +     ...+  ooooooo  +cccccccccc....
             .................................+++++++++++++++++++  ...+HARBOR   o +cccccccccc....
             ...                              +       oooooo    +.....+oo       oo+cccccccccc....
             ...                              +     ooo     oo  +.....+ o       o +cccccccccc....
             ...                              +FIRSToCONTACT  o +  ...+  ooooooo  +cccccccccc....
             ...                              +   Soo         o +  ...+           +cccccccccc....
             ...                              +     o        oo +  ...+++++++++++++..............
             ...                              +      ooo  oooo  +  ..............................
             ...                              +         ooo     +           ....     ..##########
             ...                              +++++++++++++++++++######++++++++++++++..##########
             ...                                 ..######....##########+    ooooo   +..##########
             ...                                 ..######....##########+  ooo   ooo +..##########
             ...                                 ..######..............+C.ECHO    oo+..##########
             ...                                 ..######..............+ o         o+..##########
             ...                                 ..####################+ oo      oo +..##########
             ...                                 ...  #################+   ooooooo  +..##########
             ...                                 ...  #################++++++++++++++..##########
             ...                                 ...  ##################    ....     ...
             ...                                 ...                        ....     ...
             ...........................................................................
~~~~~~~~~~~~~~.........................................................................~~~~~~~~~~~~~~
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
```

Pads (flat; ground pads are 2 cm slabs, raised pads are 0.5 m slabs with 0.8 m rails):

| Pad | Center (x, y, surface z) | Size | Rails |
| --- | --- | --- | --- |
| First Contact pad | (35, 0, 0.02) | 130 x 110 | no |
| Harbor pad | (182, 40, 0.02) | 84 x 100, inside the port loop | no |
| Concrete Echo pad | (195, -110, 0.02) | 90 x 100, end of the warehouse street | no |
| Hill base | (60, 77.5, 0.02) | 40 x 45 | no |
| Hairpin 1 | (-185, 105, 12) | 50 x 80 | yes |
| Switchback landing | (5, 150, 19.2) | 90 x 90, the second hairpin | yes |
| Summit | (-260, 180, 30) | 80 x 80 | yes |

A raised pad's rail stops wherever a road starts or ends on that edge at the pad height, so each hill leg drives straight on. The gap is the road width. `Pad Edge Tolerance Meters` (0.5) is how close the road end has to be.

Driving connections:

- First Contact pad south edge → warehouse street A (30 m) → corner → warehouse street B (30 m) → Concrete Echo pad west edge.
- Concrete Echo pad → north to port south road, → south to the pier. Warehouse C stands east of the pier-east road.
- First Contact pad east edge → parking to port (20 m) → port west road → Harbor pad. Containers fill the east half of the loop.
- First Contact pad south → parking to pier (14 m). Pier east end → port. Pier west end → west shore (12 m) → west road → hill base.
- First Contact pad north edge → hill base. Hill 1 leaves the base going west.

Hill legs (rise over horizontal run). Every leg is 20 m wide with rails and ends on a flat pad:

| Leg | From → to | Run | Rise | Grade |
| --- | --- | --- | --- | --- |
| Hill 1 | (40, 85, 0) → (-160, 85, 12) | 200 m | 12 m | 6.0% |
| Hill 2 | (-160, 130, 12) → (-40, 130, 19.2) | 120 m | 7.2 m | 6.0% |
| Hill 3 | (-40, 180, 19.2) → (-220, 180, 30) | 180 m | 10.8 m | 6.0% |

Hill 1 and Hill 2 both meet Hairpin 1 on its east edge, so you turn 180° on that pad. Hill 2 and Hill 3 both meet the Switchback landing on its west edge, so you turn 180° there too.

Warehouses, all 12 m tall: west (x 10..43, y -125..-60), east (x 77..145, y -93..-58), south (x 30..148, y -170..-127), C (x 262..320, y -150..-50). The 30 m streets keep 2 m between the road edge and each wall.

Port containers are not listed one by one. The yard at (262, 40), size 68 x 92 m, fills itself with 12 x 2.5 x 2.6 m boxes, 6 m alleys, 2 m gaps, stacks 1–3. The pier, its barrier, and the water strip did not move.

Signals (spawned at play, labels visible on the builder):

| Name | Where | Band | Radius | Room to pad edge (x / y) | Last |
| --- | --- | --- | --- | --- | --- |
| First Contact | First Contact pad (48, 0, 1) | DEEP | 38 m | 14 / 17 m | no |
| Harbor Static | Harbor pad (182, 40, 1) | MID | 32 m | 10 / 18 m | no |
| Concrete Echo | Concrete Echo pad (195, -110, 1) | SHALLOW | 34 m | 11 / 16 m | no |
| Switchback | Switchback landing (5, 150, 20.2) | DEEP | 34 m | 11 / 11 m | no |
| LAST TRANSMISSION | Summit (-260, 180, 31) | MID | 29 m | 11 / 11 m | yes |

The spawn at (0, 0) is 10 m west of the First Contact ring and faces it. Harbor Static's 10 m on the west side is open road. Its 14 m on the east side reaches the first containers.

At BeginPlay the builder writes a `LogDriftSignal` warning for any signal whose ring is not inside one pad with `Signal Pad Margin Meters` (10) to each edge. The default layout should print none. Radii avoid exactly 25, 30, 35, and 40 m because `ExpandSavedSignalDefaults` still multiplies those by 1.5.

Lock time on each default is 2 seconds. Sounds are empty, so each zone plays the procedural radio. A 60 m orange beam and a point light stand on every spot. The light and the beam turn blue when that signal locks and stay blue.

LAST TRANSMISSION cannot lock until the other four are locked. Near it, the HUD says `SIGNAL TOO WEAK` until then. The top-right counter reads `FREQUENCIES n/5`.

## Editor steps

1. In the DriftSignal project, File → New Level → **Empty Level**. Do not pick Empty Open World. This map should stay without World Partition.
2. Save it as `Content/DriftSignal/Graybox`. `Content/DriftSignal/Maps/Graybox` still cooks if that is the file you already saved.
3. Place Actors, then drag these into the level. Leave them at the default location:
   - Directional Light
   - Sky Atmosphere
   - Sky Light
   - Exponential Height Fog
4. Place Actors → search `DSGrayboxBuilder` (the C++ class). Place it at location `(0, 0, 0)`, rotation zero. The orange post on the First Contact pad is only a marker. It sits at `(0, 16, 1.5)` meters so the origin stays clear.
5. Place a **Player Start** at `(0, 0, 100)` (those numbers are centimetres). Yaw `0` faces the car east, toward First Contact. The ring's near edge is about 10 m in front of the car. The beacon stands on the far side of the ring.
6. Window → World Settings → GameMode Override → `BP_VehicleAdvGameMode`.
7. Save and press Play. The car should spawn on the First Contact pad. Signal names float above each spot. The green signal line uses tag `v11` once you drive into a radius.

## Tweaking the layout

Select the graybox actor. Everything you should edit is on it. Changing a value rebuilds the cubes in the editor.

- **Boxes** — ground, water, warehouses, pier barrier, start marker. `Center Meters` is the middle of the cube. `Size Meters` is the full size, not the half-extent. `Part` picks the color and, for Water, turns collision off.
- **Roads** — each entry is a straight segment, including the hill slopes. `Start Meters` and `End Meters` are points on the driving surface. Z is the surface, not the cube center. `Width Meters` is the drivable width. `Guard Rails` adds the 0.8 m rails on both edges. A corner is two segments that meet. It is not a curved mesh.
- **Pads** — the flat drift areas, including the hairpins and the summit. `Center Meters` Z is the driving surface. `Size Meters` is the full X and Y size. `Edge Rails` puts a rail on every edge except where a road starts or ends on it. Keep each signal on a pad with `Signal Pad Margin Meters` of room; BeginPlay logs a warning when one is not.
- **Yards** — container recipes. One entry fills rows inside `Size Meters` around `Origin Meters`. `Alley Meters` is the gap between rows. `Gap Along Row Meters` is the gap along a row. `Min Stack` and `Max Stack` are how many boxes sit on one spot. Do not add a box per container.
- **Signals** — name, location, radius in meters, required band, lock seconds, last transmission, and **Transmission Text**. The floating label updates immediately. The zone is spawned when you press Play, so the text is copied then. Edit Transmission Text on the LAST TRANSMISSION row. It is a multi-line field. The default is `LAST TRANSMISSION — message goes here`. When that signal locks, the HUD fades to near-black and types the text. Enter closes it after the line is finished. The other four rows can leave Transmission Text empty.
- **Look** — the part colors (night palette: dark purple ground, cool concrete, electric blue light; orange only on signals). Roads and ground use `M_DS_WetAsphalt`, walls, curbs, rails, and poles use `M_DS_Concrete`, neon and lamp heads use `M_DS_Neon` when those assets exist (`EDITOR_STEPS_NIGHT.md`), otherwise `BasicShapeMaterial`. `Neon Brightness` and `Lamp Head Brightness` scale the glow.
- **Lamps** — street lamps along every road every `Lamp Spacing Meters` (34), alternating sides, `Lamp Height Meters` 7.5. A lamp that would stand on a pad, another road, a building, or a yard is skipped. The default layout places 73. Only the nearest few are real lights; `ADSNightLook` owns those.
- **Neon** — roofline strips on every Building box and a ground outline around each yard. Both can be turned off.
- **Facade** — every Building box gets full-height pilasters splitting each wall into bays near `Pilaster Spacing Meters` (15), window bands at `Window Row Heights Meters` (6.5 and 9.5 m) with a fixed 55% lit pattern, and on walls of 40 m or more a loading door with a small lamp in every other bay. Windows are a separate dim part (`Window Brightness` 0.22) so the roof neon stays the brightest line.
- **Supports** — concrete pillars every `Pillar Spacing Meters` (24) under roads higher than 2 m, and at four inset corners plus the center of each raised pad. A pillar that would land on a ground road, pad, building, or yard is skipped.

Ground stays 700 x 500 unless you change that box. The water strip is the box labeled Water, centered at y = -230. Move that center, or its Y size, to shift the shore.
