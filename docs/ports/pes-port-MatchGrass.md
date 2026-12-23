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

**Known fault:** the blades cover paint on the pitch. In GF the green ring of stadium 29's centre circle disappears inside the
disc; in PES's close frame of the same stadium the painted marks show with the grass over them. PES's way is not decoded;
the candidates are the runtime mask (its blue channel sinks the blades) and `pes3ddf_turf3d_2020_Decal`.

Frame time, 1920x1080, RX 6900 XT, 300 frames, one run each on a shared machine (`--frame-stats`, `--no-grass`):

| Camera | GPU without | GPU with | Tiles |
|---|---|---|---|
| Low, 1.6 m | 1.26 ms | 4.28 ms | 568 |
| Straight down, 6 m | 2.77 ms | 3.68 ms | 299 |
| TV | 2.37 ms | 2.74 ms | 0 in both, so the difference is noise |

## Corner flags (`godot/shaders/pes_texanim.gdshader`)

`cf_common_2019E_vatB.fmdl`, technique `fox3DDF_GGX_TexAnim_NC`: 256 frames at 30 a second in a position and a rotation
texture, one column a joint (BLENDINDICES.x), the joints at rest in the last column. The shader has no wind input. Whether
PES changes `AnimeFPS` or `AnimeOffset` at run time was not looked for; the file's values are used, so all four flags move alike.

## Open: the yellow patches at the TV camera

The ground's repair patches are too bright. GF against PES from the same recovered camera, linear, lit grass:

| | PES st029 | GF st029 | not decoded | decoded after the maths | PES st021 | GF st021 | not decoded |
|---|---|---|---|---|---|---|---|
| Patch / grass, R G B | 1.12 1.11 0.69 | 3.55 2.85 0.62 | 1.08 1.06 0.26 | 1.14 1.13 0.60 | no patches | | |
| Line / grass, G | 2.6 | 5.1 | 1.8 | 4.0 | 2.39 | 3.93 | **1.06** |
| Grass R/G | 0.74 | 0.58 | 0.71 | 0.55 | 0.78 | 0.59 | 0.74 (clipping) |
| Stripe contrast, G | 0.022 | 0.063 | 0.033 | 0.079 | 0.032 | 0.071 | 0.036 (clipping) |

- "Not decoded" is `turf_bsm` read without the sRGB decode, grain filtered linearly. It blows stadium 21 out: rejected.
- "Decoded after the maths" does the whole albedo in sRGB and decodes the result; not tried on stadium 21, and worse on two rows.
- A blend weight of about 0.05 fits R and G but not blue (0.69). Nothing scales the weight: PS asm 99-100 takes t7.a as it is,
  the live constant buffer holds RepairColor 0.3127 0.402 0, and GF's patches follow the file's alpha (correlation 0.77).
- What would settle it: the view format PES gives `turf_bsm_alp_rgba32`. The file is flagged sRGB; the engine's format mapping was not found.
