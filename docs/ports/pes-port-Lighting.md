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

## The sun

The row at 0x2282A40 of capture seq28042 is `cb3[0..1]` of the sun pass; PES's sky constants behind it hold the same direction with 150000 x pi x 0.2.

| What | PES | State |
|---|---|---|
| Colour | `.atsh` light at the time of day x the span's `skyLightSunScale` (0x1419558C0, the factor from settings +0x248) / pi. Stadium 33 at 17:30: 3402.27 2489.56 1233.63 | equal to 0.1; the division is seen in the values, its code was not looked for |
| `.atsh` halves | exponent 31 is an ordinary exponent; the reader cut every such value to 131008 | proven: 17:24 is 118016 90624 46336 |
| Direction | Jensen's night sky model with PES's own precession (0x1419539F0, 0x141953890, 0x141953580): 0.390438 0.305817 0.868351 | equal to 2e-6; north angles other than 90 not checked |
| Sun below the horizon | PES's "moon" is the opposite point of the sky and takes the light over, colour as before (0x1419543E0, 0x1419558C0). Rigs at latitude 45, longitude 90 (stadium 21) are in this case all day | equal to a live reading to 1e-4 |

The old formula, `sunLux` x pi x `skyColorSunScale`, is the sun of the sky picture. It was about 19 times too strong for the pitch.
**APPROX:** on rigs whose sun is down, GF's sky picture still gets a full sun from the opposite point; PES gives its sky only `moonLux`.

## Exposure

At the captured moment (stadium 33, PES's camera, first frame) GF's metered luminance is 191.5, PES's 193.7 (0.1422 at EV -10.41): GF would
settle at EV -10.39. One moment only. The law is slow near its target, in PES as in GF, so single frames can differ by some tenths of an EV.

## Measured (linear, same cameras as `pes-port-MatchGround.md`, stands full, 60 frames, so not quite settled)

| | PES st029 | before the sun | after | PES st021 | before the sun | after |
|---|---|---|---|---|---|---|
| Grass G | 0.127 | 0.150 | 0.125 | 0.146 | 0.250 | 0.162 |
| Grass R/G | 0.54 | 0.58 | 0.51 | 0.60 | 0.61 | 0.65 |
| Grass B/G | 0.08 | 0.10 | 0.12 | 0.07 | 0.03 | 0.07 |
| Line / grass, G | 7.7 | 5.4 | 4.5 | 6.9 | 4.0 | 6.0 |
| Stripe contrast, G | 0.055 | 0.079 | 0.086 | 0.068 | 0.094 | 0.076 |
| Shaded / lit grass, R G B | no shade in view | | | 0.36 0.49 0.59 | not measured | 0.48 0.59 0.50 |

- The shade on stadium 21 is a slope over 5 m in GF and a sharp edge in PES, so GF's darkest strip is not full shade. The values alone predict
  0.31 0.42 0.66.
- PES's stadium 29 frame has other paint (dashes) than the installed pitch, so its line ratio may come from another texture.

## Open, the largest first

1. **Occlusion** (t13) multiplies the whole sum in PES; GF has none. Next: decode the SSAO passes.
2. **Shadow edge of the near stand.** PES filters a precomputed shadow map for the stadium (`SSLighting_Sun_PrecomputeShadow`, only its start read); GF's
   edge is 5 m wide (light_angular_distance 2 degrees and a blur of 2.5). Next: read the filter's taps and radius there.
3. Not started: the selected man's ring under the blades; the black wedge beside the goal line.
