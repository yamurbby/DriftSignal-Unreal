# M3 graybox district

`ADSGrayboxBuilder` builds this from instanced engine cubes. The actor origin is the parking center. Array values are meters. X is east, Y is north, Z is up. One Unreal unit is one centimetre; the builder multiplies by 100.

Nothing here was opened in the editor. The steps below are the ones to click.

## Layout

```
        y (north)
        ^
        |                     SUMMIT (-260, 180, z=30)
        |                    /
        |              hill 4 (rails)
        |             /
        |     hairpin 3 (-150, 220, z=20)
        |        |
        |   hill 3
        |        |
        |  SWITCHBACK hairpin 2 (-40, 100, z=12)
        |        |
        |   hill 2
        |        |
        |  hairpin 1 (-180, 10, z=6)
        |       /
        |  hill 1
        |     /
        | (-60, 60) ---- west road ---- (-250, 60)
        |    |                               |
        | parking ---- warehouse street ---- |     PORT LOOP
        |  100x100    (50,0)-(90,0)-(90,-100)-(200,-100)   center (220, 40)
        |    |                               |     outer 200 x 140, road 20 m
        |    |                               |
        |    +----------- PIER y=-200 -------+     from x=-250 to x=250, road 14 m
        |    water strip y=-230 (no collision), south edge of the 700 x 500 ground
        +------------------------------------------------> x (east)
```

Driving connections, so none of the areas is a dead end:

- Parking east gap → warehouse street (16 m) with two corners, ending at (200, -100).
- That corner → port south road, and → the pier.
- Parking south gap → pier. Pier east end → port south road.
- Pier west end → west shore road → hill start. Parking north gap → the same hill start.
- Hill, 12 m with 0.8 m rails on both edges, up to the 30 x 30 summit slab.

Hill grades (rise over horizontal run), all under 10%:

| Leg | From → to | Run | Rise | Grade |
| --- | --- | --- | --- | --- |
| Hill 1 | (-60, 60, 0) → (-180, 10, 6) | 130 m | 6 m | 4.6% |
| Hill 2 | (-180, 10, 6) → (-40, 100, 12) | 166 m | 6 m | 3.6% |
| Hill 3 | (-40, 100, 12) → (-150, 220, 20) | 163 m | 8 m | 4.9% |
| Hill 4 | (-150, 220, 20) → (-246, 185, 30) | 102 m | 10 m | 9.8% |

Port containers are not listed one by one. The yard at (220, 40), size 152 x 92 m, fills itself with 12 x 2.5 x 2.6 m boxes, 6 m alleys, 2 m gaps, stacks 1–3.

Signals (spawned at play, labels visible on the builder):

| Name | Where | Band | Radius | Last |
| --- | --- | --- | --- | --- |
| First Contact | East of the spawn (68, 0, 1) | DEEP | 60 m | no |
| Harbor Static | Port south road (140, -20, 1) | MID | 52.5 m | no |
| Concrete Echo | Warehouse corner (90, -100, 1) | SHALLOW | 45 m | no |
| Switchback | Hairpin 2 (-40, 100, 12) | DEEP | 45 m | no |
| LAST TRANSMISSION | Summit (-260, 180, 31) | MID | 37.5 m | yes |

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
4. Place Actors → search `DSGrayboxBuilder` (the C++ class). Place it at location `(0, 0, 0)`, rotation zero. The orange post in the parking pad is only a marker. It sits at `(0, 16, 1.5)` meters so the origin stays clear.
5. Place a **Player Start** at `(0, 0, 100)` (those numbers are centimetres). Yaw `0` faces the car east, toward First Contact. The ring's near edge is about 8 m in front of the car. The beacon stands on the far side of the ring.
6. Window → World Settings → GameMode Override → `BP_VehicleAdvGameMode`.
7. Save and press Play. The car should spawn in the parking pad. Signal names float above each spot. The green signal line uses tag `v11` once you drive into a radius.

## Tweaking the layout

Select the graybox actor. Everything you should edit is on it. Changing a value rebuilds the cubes in the editor.

- **Boxes** — ground, water, parking slab, curbs, warehouses, pier barrier, summit, start marker. `Center Meters` is the middle of the cube. `Size Meters` is the full size, not the half-extent. `Part` picks the color and, for Water, turns collision off.
- **Roads** — each entry is a straight segment, including the hill slopes. `Start Meters` and `End Meters` are points on the driving surface. Z is the surface, not the cube center. `Width Meters` is the drivable width. `Guard Rails` adds the 0.8 m rails on both edges. A corner is two segments that meet. It is not a curved mesh.
- **Yards** — container recipes. One entry fills rows inside `Size Meters` around `Origin Meters`. `Alley Meters` is the gap between rows. `Gap Along Row Meters` is the gap along a row. `Min Stack` and `Max Stack` are how many boxes sit on one spot. Do not add a box per container.
- **Signals** — name, location, radius in meters, required band, lock seconds, last transmission, and **Transmission Text**. The floating label updates immediately. The zone is spawned when you press Play, so the text is copied then. Edit Transmission Text on the LAST TRANSMISSION row. It is a multi-line field. The default is `LAST TRANSMISSION — message goes here`. When that signal locks, the HUD fades to near-black and types the text. Enter closes it after the line is finished. The other four rows can leave Transmission Text empty.
- **Look** — the nine colors. They tint `/Engine/BasicShapes/BasicShapeMaterial` through its `BaseColor` parameter.

Ground stays 700 x 500 unless you change that box. The water strip is the box labeled Water, centered at y = -230. Move that center, or its Y size, to shift the shore.
