# PES's light on every material

## Done

| What | PES | State |
|---|---|---|
| Sum | `DeferredRendering`: (albedo x diffuse + specular) x occlusion, then fog. No 1/pi anywhere | proven (shader) |
| Direct light | `SSLighting_Sun_NoShadow`; F0, tint and wrap weight from the material's row of `material_params.fmtt` | proven (shader); Fresnel is Schlick, inferred: PES's table is not found |
| Sky light | `SH_SphereMap`: v^T M v with cb7. Capture seq28042 holds the matrices at 0x22CFC90 (stadium 33, 17:30). They equal 0.4 x the `.atsh` rows, 5/6 of the 17:24 row and 1/6 of the 18:00 one, to all printed digits. 0.4 is the rig's `daySkyAmbientScale` | proven (27 values) |
| Colour maths of kits, skin, hair and eyes on the encoded texel | as the pitch, `pes-port-MatchGround.md` | the format is proven, the decode in the lighting inferred there |

In GF: `pes_light.gdshaderinc` is the one light of the pitch, grass, decals, stands, kits, skin, hair and eyes. Before, all but the
pitch, the grass and the decals had Godot's own, pi times too dark in the sun. `PesLighting` sets the three matrices as global shader parameters.

Stand-in: the cloth preset is the one of fabric number 0 (150 shirt, 157 pants, 147 socks); the kit's own number is not read.

## Measured (linear, same cameras as `pes-port-MatchGround.md`, stands full)

| | PES st029 | before | after | PES st021 | before | after |
|---|---|---|---|---|---|---|
| Grass G | 0.127 | 0.178 | 0.150 | 0.146 | 0.254 | 0.250 |
| Line / grass, G | 7.7 | 5.2 | 5.4 | 6.9 | 3.9 | 4.0 |
| Stripe contrast, G | 0.055 | 0.091 | 0.079 | 0.068 | 0.094 | 0.094 |

Players, skin, kits, stands and sky were looked at, not measured.

## Open, the largest first

1. **The sun is far too strong.** On PES's stadium 21 frame shaded grass / lit grass is 0.36 0.49 0.59 (R G B); the sun and sky GF now has predict
   0.05 0.07 0.11. The capture has a likely sun row 100 times (first at 0x2282A40): direction 0.3904 0.3058 0.8684, colour 3402 2490 1234.
   GF gives that rig 0.163 0.343 0.925 and 64652 64652 22867. That it is the sun is inferred from its colour and its place before a unit vector.
   Next: find who writes 0x2282A40 (`off/play.sh --word`), then port its colour and direction. It probably also moves the exposure, the
   stripes, the lines and the strength of the players' shadows, so do it before any of those.
2. **Exposure.** PES's live values for this match (viewport 0x2195F10): EV -10.41, limits -14 and -5, compensation -0.33, key 0.18,
   measured luminance 0.142. The limits, compensation and key equal the rig file's. Next: with the sun right, compare GF's EV on stadium 33.
3. **The crowd** (`pes_audience.gdshader`, MatchAudience's) still has Godot's light, so it is now too dark beside its seats.
   Next: include `pes_light.gdshaderinc`, write `BACKLIGHT` and `IRRADIANCE`, decode the colour last.
4. **Occlusion** (t13) multiplies the whole sum in PES; GF has none. Next: decode the SSAO passes.
5. **Shadow edge of the near stand.** PES filters a precomputed shadow map for the stadium (`SSLighting_Sun_PrecomputeShadow`, only its start read); GF's
   edge is a wide band of noise. Next: read the filter's taps and radius there.
6. Not started: the selected man's ring under the blades; the black wedge beside the goal line.
