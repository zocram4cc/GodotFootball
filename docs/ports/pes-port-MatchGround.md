# The pitch's colour: how PES reads its textures

## PES decodes no texture; the lighting decodes the finished albedo

| What | Evidence |
|---|---|
| `pitch_alp` is BC3_UNORM (DXGI 77), and so is its view | capture seq28042: the only 4096 x 2048 texture with 11 mips, D3D11 description at 0x29189824, its view at 0x291A4F10 |
| `turf_bsm_alp_rgba32` is B8G8R8A8_UNORM (87), and so is its view | two 1024 x 1024 textures with 9 mips in that layout, both 87. Matched by size, mips and layout, not by path |
| No BC texture of the game is sRGB | 481 BC1, 349 BC3 and 23 BC7 textures, all UNORM; none in 72, 78 or 99. So the ftex sRGB flag (0x02) and the `_SRGB` role names do not choose the format |
| The G-buffer's albedo holds encoded colour | `fox3ddf_blin_2mt_layerb` decodes its two textures, blends them and encodes the result again before it writes o0 |
| The lighting reads linear colour | `DbgView_GBuf_Albedo` encodes what it reads; two full-size BGRA8 typeless targets have both UNORM (87) and sRGB (91) views |

That GB0 is one of those two targets, written through 87 and read through 91, is inferred from the last two rows.

So the pitch and turf shaders do their whole colour maths on the values in the file, and only the result is decoded.
`RepairColor` is an encoded colour too; it reaches the shader as the file has it (0.3127, 0.402, 0). Every shader that does more than
pass a texture on is affected; only the pitch and the 3D grass are changed here.

## The PES frames were read wrongly before

The OBS frames of stadiums 29 and 21 are sRGB-encoded twice. The scoreboard shows it: blue 79 124 209 in the frame, 29 58 171 in GF,
28 58 173 in another capture of the game. The PES columns of `pes-port-MatchGrass.md` lack that second decode. Correct values, linear, same cameras:

| | PES st029 | before | after | PES st021 | before | after |
|---|---|---|---|---|---|---|
| Repair patch / grass, R G B | 1.17 1.15 0.59 | 3.42 2.75 0.67 | 1.12 1.11 0.64 | no patches | | |
| Grass R/G | 0.54 | 0.58 | 0.56 | 0.60 | 0.60 | 0.60 |
| Grass B/G | 0.08 | 0.08 | 0.09 | 0.07 | 0.03 | 0.03 |
| Line / grass, G (the line is at or near white) | 7.7 | 5.3 | 5.2 | 6.9 | 3.9 | 4.0 |
| Stripe contrast, G | 0.055 | 0.063 | **0.082** | 0.068 | 0.071 | **0.087** |
| Grass G | 0.127 | 0.171 | 0.181 | 0.146 | 0.254 | 0.250 |

Open:
- The mowing stripes are now stronger than PES's. On stadium 29 they were 0.063 with the pitch's specular and ambient reflection switched off, so
  the specular (Fresnel table not found, level never checked) is the first suspect.
- The grass is 1.4 (st029) and 1.7 (st021) times brighter than PES's. Exposure is the suspect (GF's stands were empty); not tested.

## The grass disc

- **Dark rim and dark noise:** Godot turns the normal of a back face round, so half the blades were lit from below. PES gives every
  blade the turf's normal; the shader now undoes the turn.
- **Paint:** the runtime mask is not the way: its global (0x1437CB0F0) is PES's transparent black texture. In PES's celebration
  frame of stadium 29 the blades themselves have the paint's colour. GF gives each blade the colour of the `pitch_scratch` decal it
  stands on. **APPROX:** PES's mechanism is not decoded.
- **Paint's light:** `pes_blin_decal` had Godot's own light, which divides by pi; the sun is set for shaders that do not. It now has the light of
  `pes_ggx_decal`.
- The ring under the selected man is still hidden by the blades.
