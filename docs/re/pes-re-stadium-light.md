# The precomputed light of a stadium (Enlighten)

20 of the 77 stadiums bring it in `stNNN.fpk` (`.rc.sse` `.iw.sse` `.caw` `.vis` `.pat` `.rnt` `.puv`, qualities High and Medium, and
`EnlightenProbeSet*.ps.sse`). Everything below is seen on stadium 29, quality High.

## PES's solver runs

`SolveLight` (`apps/pes_match_light.cpp`, development build `pes_match_emulate`, `PES_LIGHT=FOLDER` with the files taken out of the pack) calls PES's own functions:

| step | function |
|---|---|
| core, workspace, colours, visibility from their files | `0x14178D7D0`, `0x14178D560`, `0x14178D390`, `0x14178D710` |
| second bounce's scale, buffers, albedo (`.pat`) | `0x14178DB40`, `0x14178DBD0`, `0x14178DA90` |
| a probe set from its file | `0x14178EF30` |
| direct light on the surfaces | `0x14178E260` |
| the bounces, written into two textures | `0x14178DF90` |
| a probe set's light | `0x14178F290` |

Three turns and 48 probe sets take 1.5 s. The first texture is R11G11B10F (the light), 184 x 244; the second holds a direction in 8-bit channels (inferred
from its picture). As a picture the first is plausible: pitch and roofs bright, the seats under the roofs dark. It has not been compared with PES's own yet.
The sun and the sky come from the record of one captured match (17:30).

## `.puv`: which point takes its light where

```
"PUV" marker, u32 number of pieces
per piece: 16 bytes id, u32 points, u32 2046, then points * (float u, float v) on the light texture
```

Read to the last byte: 19 pieces. 18 have exactly the number of vertices of one model of the stadium (`front1` 8960, `back2` 11803, ...; `left1` and `right1`
share 5767, so the id has to tell them apart). One of 5223 points has no model yet; it is not the pitch (5162). The `*_probe` models are not in the list:
[INFERENCE] they take their light from the probe sets.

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

## Open

- where the id stands in the model or the `.fox2`; the piece with 5223 points;
- a comparison with a PES frame of such a stadium.
