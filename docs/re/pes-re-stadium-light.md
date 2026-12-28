# The precomputed light of a stadium (Enlighten)

20 of the 77 stadiums bring it in `stNNN.fpk` (`.rc.sse` `.iw.sse` `.caw` `.vis` `.pat` `.rnt` `.puv`, qualities High and Medium, and
`EnlightenProbeSet*.ps.sse`). Everything below is seen on stadium 29, quality High.

## PES's solver runs

`pes_match STATE IMAGE ROOT --stadium-light FILE --stadium N [--night 1] [--weather 1] [--season N]` (`apps/pes_match_light.cpp`) calls PES's own functions on
the user's own files and writes one file, in about a second. The viewer keeps it under `user://stadium_light` (`godot/match/pes_stadium_light.gd`).

| step | function |
|---|---|
| core, workspace, colours, visibility from their files | `0x14178D7D0`, `0x14178D560`, `0x14178D390`, `0x14178D710` |
| second bounce's scale (the stadium's `secondaryBounceScale`), buffers, albedo (`.pat`) | `0x14178DB40`, `0x14178DBD0`, `0x14178DA90` |
| the sky's nine coefficients as a cube of 2 x 2 texels a side | `0x14178F3F0`, `0x14178FA70`, `0x14178F4F0` |
| a probe set from its file | `0x14178EF30` |
| direct light on the surfaces, then the bounces into two textures: three turns, as PES does after a change (`0x1416F0B20`) | `0x14178E260`, `0x14178DF90` |
| a probe set's light | `0x14178F290` |
| the probes' five 3D textures: manager, textures, a set in, clear, grid, atlas | `0x14238FB90`, `0x142390090`, `0x14238FD40`, `0x14238FEB0`, `0x142390480`, `0x1423904B0` |

The first texture is R11G11B10F (the light), the second RGBA8 (the direction). Sun and sky are the picture's own (`src/pes/lighting.cpp`): for stadium 33 at 17:30 they
equal those in a captured match to the digit (sun 3402, 2490, 1234). Against a PES picture of stadium 29, by the ratios of its own surfaces, since the exposures differ: wall to
walkway about 1.5 in both, with the open sky 4 to 7.

## `.puv`: which point takes its light where

```
"PUV" marker, u32 number of pieces
per piece: 16 bytes id, u32 points, u32 2046, then points * (float u, float v) on the light texture
```

Read to the last byte: 19 pieces. 18 have exactly the number of vertices of one model of the stadium (`front1` 8960, `back2` 11803, ...; `left1` and `right1`
share 5767, so the id has to tell them apart). The id is the `guid` of the model's `EnlightenStadiumModel` in the `.fox2`, written as two 64-bit numbers.
The `*_probe` models are not in the list: they take their light from the probes.

## How the shader uses it (`fox3ddf_ggx_en`, against `fox3ddf_ggx`)

The models of these stadiums are drawn with the `_en` version of their shader. It has the point's place on the light texture as a second pair of coordinates and
three more textures: t12 the light, t13 its direction, t14 a normal per texel (`.rnt` by its look, [INFERENCE]). It writes a fifth target, the light from all
around, which `EnlightenSky` fills from the sky's SH9 for everything else.

```
N = normalize(t14 * 2 - 1),  D = normalize(t13 * 2 - 1),  n = the pixel's normal from its normal map      all in view space
q(x) = (2 h^3 - h^4) * 10/3 - 1        with h = (x + 1) / 2
k = min(N.D, 0) + 1
ratio = (1 + k q(n.D)) / (1 + k q(N.D))
w = 0.5 - 0.5 N.n
target = t12 * (ratio * (1 - w) + albedo * w) * exposure (cb2[23].z)
```

In words: a surface takes the light of its texel, more of it if its own bumps turn towards where that light comes from; what turns away from the texel's normal
takes a little of the surface's own colour instead.

## The probes (`EnlightenPPPI`)

Everything that is no stand (crowd, men, ball, grass, nets) is lit per pixel, in the same target: `t0` is a grid of 64 x 64 x 448 texels, seven levels of 64^3 cells, the
finest 2 m wide, each level twice the last. A texel names a brick in the atlas (byte 0, 1, 2 for x, y, z) and its size in finest cells (byte 3). `t1` to `t3` are
96^3 RGBA half textures, one for each colour, of 32^3 bricks of 3^3 probes: x the light, yzw the way it comes from. `t4` holds how open the place is; it only dims
reflections and is not used here.

```
r = |yzw| / x,  p = 1 + 2 r,  a = (1 - r) / (1 + r),  q = 0.5 + 0.5 dot(n, yzw / |yzw|)
light = x * (a + (1 - a) (p + 1) q^p)
```

PES moves the grid with the camera; here it stands round the pitch's middle.

**The ground is a border between bricks** (27-12-26). The pitch lies at height 0, and so does a border. Our shader works a pixel's place back from the camera, a hair above or below 0 by
rounding, so the pitch took its light now from the bricks above, now from those below the ground, which are up to 5 % darker: a slight flicker over the whole field whenever the camera
moved, with straight edges. The light is now asked for 1 cm off the surface. Stadium 54 in play, jump from picture to picture: 1.47 brightness steps of 255 before, 0.02 after. Shown not to
be the cause: the sun's shadow, the lamps, the reflections, the film's compression.

## Open

- one piece of stadium 29, of 5223 points, has no model in this install (its pitch is a changed one without the id);
- a comparison with a capture of PES in such a stadium, memory and picture of one frame.
