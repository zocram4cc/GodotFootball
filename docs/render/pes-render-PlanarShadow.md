# The men's shadows on the grass (PES 2021's planar shadow), 25-12-26

Closes the open texture `t5` ("planarShadow") of the grass shader. Read from `PesShaders_dx11.fsop` (`PlanarShadowNightOpaque`, `modelShadow_blur_*`,
`pes3ddf_turf3d_2020_PlanarShadow`) and from the memory of a running match (captures `54nf_play`, `29nf_play`): the shader's constants stand there as the
card gets them. C: read or measured. INF: concluded. Built: `godot/match/pes_lamp_shadows.gd` and the shaders `pes_lamp_shadow*`; by night only.

## What PES does (C)

1. For each lamp every man's model is drawn once more, flattened onto the ground (y = 0.001 m), into a picture of the screen's size with four channels.
2. The picture is blurred along x, then along y.
3. The grass shader reads it at its own place on the screen: `light = saturate(1 - 2 (r + g + b + a))`.

A vertex P (skinned, moved 0.02 m outward along its normal, y at least 0), lamp L:

    ray      = (P - L) scaled so that its y is -1
    place    = P + ray * P.y                      on the ground
    d        = length(ray * P.y)                  metres from the vertex to its shadow
    strength = saturate(1 - 0.2 d) / (1.2 + 0.5 d + 0.25 d^2)
    colour   = strength * light_factor(place.x / 160 + 0.5, place.z / 80 + 0.5)

`light_factor` is `Asset/model/bg/modelShadow/#windx11/light_factor.ftex`, four channels.

| shader constant | value | meaning |
|---|---|---|
| `cb5[8]` | 0 or 1, 1.8, 0, 4096 | x: skinned; the rest is not read by this shader |
| `cb5[9]` | 1.2, 0.5, 0.25, 0 | the divisor's three numbers |
| `cb5[10]` | 0.2, 1, 0.02, 0 | fading by distance, its start, outward along the normal |
| `cb5[11]` | lamp, 1 | the lamp's place; w = 0 would make it a direction |

The lamps are the same in both stadiums looked at: (-60, 60, -50), (60, 60, -50), (-60, 60, 50), (60, 60, 50) metres. By day the object holds another set:
one light at (0, 100, 0), divisor 1.7, 1, 0 (as stored; the finished constants by day were not looked at).

Blur, both directions the same: five samples at -4, -2, 0, 2, 4 times a step, weights 1 2 4 2 1 over 10. The step in pixels is
`(a saturate((c + 0.00001)(w - max(r, g, b, a))) + b) (1 - saturate((k1 - depth) k0))` with `cb5[9]` = (a, b, c, w), `cb5[10]` = (k0, k1): the fainter the shadow, the
softer. These six values have not been looked up in the captures yet.

Objects: `fox::gr::PluginPlanarShadow` (vtable `0x142A05D70`) holds three `PlanarShadowParameter` (`0x142A05D58`, 0x78 apart from `+0xC0`): lamps' list at `+0x18`, the
divisor at `+0x30`, `0.2` at `+0x40` and `+0x44`, `1` at `+0x58`, outward 0.01 at `+0x60` (the finished constant is 0.02). `MainExec` (`0x1417F4940`) is protected.

## How it is built here, and what differs

- Every man has a body for his shadow alone (`src/gdext/pes_shadow_body.*`: vertices within 3 cm on one bone are one). It holds the meshes with the flag "casts no
  shadow" as well: PES's picture shows their shadows (`54nf_play`).
- The four lamps share one picture of the ground in view, not of the screen; where shadows of one lamp overlap the strongest wins (INF).
- `light_factor`'s channels are the lamps' parts of the light in the order of the list: each is brightest at its lamp's corner (looked at). So each lamp has its own.
- The grass shaders multiply the turf's colour, before it is taken from sRGB, by the light: `o0 = colour * v1.z` in `pes3ddf_turf3d_2020_PlanarShadow` and
  `Primitive_PolyGrassPlanarShadow4` (C).

## Open

- The blur's six numbers; ours reaches 0.12 m, provisional.
- By day PES has one light straight above; not built.
