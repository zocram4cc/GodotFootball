# PES's 3D grass and corner flags in GF

## The grass disc (`src/pes/turf.hpp`, `src/gdext/pes_turf.*`, `godot/shaders/pes_turf3d.gdshader`)

Read from `SceneTurf3dNodeImpl` (vtable 0x142AA2EE0, update 0x141A34E80; one live object in capture seq28042).

| What | Where |
|---|---|
| Centre: where the middle of the screen's bottom edge meets y = 0 | 0x141A343F0 |
| No grass when view depth there / proj[1][1] > 5 (half the screen shows more than 5 m), or the centre is off the turf | 0x141A36B80-0x141A36BDC |
| 51 x 51 tiles of `turf3dtexlodu4.fmdl` at 0.5 m, inside 12.5 m, moved in 0.5 m steps | 0x141A37590, 0x142633FFC, 0x141A3725A |
| Each tile turned by a quarter-turn table of 281 x 159 slots, filled at random at load | 0x141A34740, 0x141A34860 |
| `Parameter0/1` (cb4[3], cb4[4]): the ball now and before, at most 0.25 m apart. They push the blades aside | 0x141A372F2-0x141A373C5 |
| Blades sink 0.06 m towards the rim; colour, stripes and the ground's normal are worked out per vertex | `pes3ddf_turf3d_2020` VS and PS |

**At the TV camera PES draws no 3D grass.** The pose recovered from a PES frame of stadium 29 gives about 7 m against
the limit of 5. What shows there is the ground shader alone.

Corrections to older reports: the parameters are the ball, not wind; the blades are lit with the turf's normal, not their
own (TurfFins 1.2); the mowing stripes are in `pitch_grain_alp` R and G and reach the ground too (TurfMask 1.4 says no file has them).

Not ported: the runtime mask (t1, taken as empty), PES's planar shadow (t5, Godot's shadows instead), the drop of tiles
in a nearly unseen disc (the camera's planes do it).

PES draws every tile whole. We leave out of a tile 6 m or more from the middle of the disc the blades that have sunk wholly under the
ground there (`TURF_BAND_FROM_M`, `src/pes/turf.hpp`), draw the tiles from near to far, and work out each corner of a tile once. The
picture is the same, and [pes-render-Smoothness.md](../render/pes-render-Smoothness.md) has what this saves.

Paint on the blades, and the rim: `pes-port-MatchGround.md`.

Frame time, 1920x1080, RX 6900 XT, 300 frames, one run each on a shared machine (`--frame-stats`, `--no-grass`):

| Camera | GPU without | GPU with | Tiles |
|---|---|---|---|
| Low, 1.6 m | 1.26 ms | 4.28 ms | 568 |
| Straight down, 6 m | 2.77 ms | 3.68 ms | 299 |
| TV | 2.37 ms | 2.74 ms | 0 in both, so the difference is noise |

These are from before 27-12-26. The model has every blade twice, once for either side, and the shader draws both sides: each is drawn once now, and corners alike are one. In
replays at stadium 54 the blades take about 3 ms where they took 4 to 5; the picture is the same.

## The sheen (`godot/shaders/pes_grass_sheen.gdshaderinc`, 26-12-26)

`DR_VolFog_TppTonemap`, the pass that puts the picture together, has a branch for shading model 3 (ground and blades alike):

    albedo += GB2.w x colour x scale x F        specular light x M

- GB2.w: `lin` (the turf's alpha ^ 1/2.2) x the slope table's **blue** x mix(v^0.1, v^17.094, V.y^0.05), v = lin x pitch red
  (`pes3ddf_pitch_2020` PS, `pes3ddf_turf3d_2020` VS `o5.z`).
- With a sun (`cb4[2]` = its direction of travel in view space, w 1): F = (0.5 z + 0.5)^1.2 with z against the light, x 1 lit and
  0.5 in its shadow; scale 1.55, colour (0.45, 1, 0); M = 2 lit, 0.5 in the shadow.
- Under lamps alone (`cb4[2]` = world up, `cb4[6]` = the pitch's long axis, both in view space): F = sat(5 x (1 - 0.85 |along|) x
  (1 - |up|)); scale 0.7, colour (0.49, 1, 0); M = 1.
- The numbers: the composition object `*0x1437C8EB0` (`+0x20`.. with a sun, `+0x30`.. without; built at `0x1419511C0`, the sun
  set's defaults at `0x141923BE0`), the same in all 14 captures, and the constant buffers uploaded in their memory hold them.
  A match has the sun set when its rig lights by the sun (stadium 29 on a fine evening; no captured rain or stadium 54).

Light before exposure, PES / ours before / with the sheen (26-12-26):

| view | grass | R | G |
|---|---|---|---|
| walk-in 29 dry night, blades | near | 26 / 18 / 23 | 66 / 44 / 54 |
| walk-in 29 dry night, painted | far | 72 / 49 / 65 | 151 / 100 / 136 |
| walk-in 29 wet night | near | 20 / 10 / 17 | 41 / 23 / 34 |
| walk-in 29 wet night | far | 54 / 37 / 60 | 97 / 58 / 103 |
| walk-in 54 dry night, wide | | 87 / 68 / 86 | 158 / 116 / 150 |
| play 29 dry night, whole pitch (median) | | 42 / 48 / 44 | 74 / 81 / 79 |
| play 54 dry night, whole pitch | | 63 / 58 / 70 | 116 / 100 / 126 |
| play 29 wet night, whole pitch | | 28 / 29 / 34 | 50 / 48 / 59 |

So the flat view is nearly PES's, and from the match's camera under lamps the pitch is now up to a quarter brighter than PES's
(29 wet night), where it had been right without the sheen. PES's constants leave the sheen whole in that view, so the excess
is in another term; which one is OPEN. It is not the grass's specular light: without any, that view's pitch is 2 % darker. Also open: the blades near by are still a sixth short, wet and dry; PES's shadow
target (`t14`) is not captured, we take the sun's shadow for it (29's low evening sun reaches none of the pitch); in a sun-lit
place the sheen's share of the sky's light stays as in the shade (Godot shows `fragment()` no shadow).

Paint and lines on the pitch are grass with metal (`pes_pitch_paint.gdshader`, `pes-port-MatchPeople.md` 7).

## Corner flags (`godot/shaders/pes_texanim.gdshader`)

`cf_common_2019E_vatB.fmdl`, technique `fox3DDF_GGX_TexAnim_NC`: 256 frames at 30 a second in a position and a rotation
texture, one column a joint (BLENDINDICES.x), the joints at rest in the last column. The shader has no wind input. Whether
PES changes `AnimeFPS` or `AnimeOffset` at run time was not looked for; the file's values are used, so all four flags move alike.

## The yellow patches at the TV camera

Solved: `pes-port-MatchGround.md`, which also corrects the PES values this section had.
