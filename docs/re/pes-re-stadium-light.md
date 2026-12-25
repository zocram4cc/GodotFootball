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

## Open

- where the id stands in the model or the `.fox2`; the piece with 5223 points;
- how PES's shader mixes this light with the sun, the sky and the direction texture;
- a comparison with a PES frame of such a stadium.
