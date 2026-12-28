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

At the captured moment (stadium 33, PES's camera) PES's metered luminance is 193.7 (0.1422 at EV -10.41), so PES had settled: the law rests at
0.18 x 2^-0.33 = 0.143. GF meters 213 to 219 there and settles at EV -10.50, with the occlusion below at -10.48. An earlier reading of 191.5 was taken in GF's first frames, in which the
unfinished reflection probe kept the sky light off the pitch.

**The probes** (`.rpd`) give reflections alone. Godot's also put their own diffuse light in place of the sky's inside their box, from about the eighth
frame on: 227 to the meter, EV -10.55, a pitch that brightened at once. PES's diffuse sky light is `SH_SphereMap`; the probes' ambient is off now.

## Measured (linear, same cameras as `pes-port-MatchGround.md`, stands full, 240 frames, so settled)

| | PES st029 | GF | PES st021 | GF before the unlit materials | GF now |
|---|---|---|---|---|---|
| Grass G | 0.127 | 0.095 | 0.146 | 0.147 | 0.122 |
| Grass R/G | 0.54 | 0.43 | 0.60 | 0.65 | 0.64 |
| Line / grass, G | 7.7 | 6.4 | 6.9 | 6.0 | 5.9 |
| Stripe contrast, G | 0.055 | 0.095 | 0.068 | 0.079 | 0.086 |
| Shaded / lit grass, G | no edge in view | | 0.49 | | 0.36 |
| Shadow edge, width | | | 0.5 m | | 0.5 m (4.25 m before) |
| Shadow edge, z | | | -29.75 | | -28.75 |

- Stadium 21 fell from 0.147 to 0.122 because its sky box, now as bright as PES makes it, shows through the strip where PES has the ad boards.
  GF does not draw those, so the exposure closes.
- On stadium 29 GF has the whole view in the end stand's shade. Whether PES's frame has it too cannot be seen in the picture.

Measured again 24-12-26, same cameras, before and after the probes' ambient went off: stadium 29 grass G 0.095, 0.105; stadium 21 0.122, 0.120.

- **Stadium 33:** GF's scene is still 10 to 13 % brighter to the meter than PES's, so the picture is 6 % darker. Grass there about 0.075 0.122 0.010. The
  hills and the water, all lit, give a third of the metered light. OPEN: which part is too bright. Ruled out: the occlusion (a sixth of the gap at most),
  unlit materials, the men's materials of 23-12-26, the shadow flags. Its ad pack is empty, so no boards are missing there.
  By parts, to the meter, of 215 (occlusion on; men in view): the pitch 123, hills, water and men 75; by light: sky 121, sun 93; gloss and reflections of the scenery 0.
- **The shade on stadium 21** is warmer in PES than ours: R/G 0.45 against 0.37, 0.49 of the lit grass against 0.36. About an eighth of the sun in the shade
  gives both (INF, from the numbers). It would brighten the meter, so it is not what is wrong on stadium 33.
- **Exposure on stadium 33 with the boards in:** PES's camera of the capture held, 420 frames: EV -10.433, PES -10.41 (1.6 %; -10.478 without the boards). The hoardings
  were most of the gap. The pitch rose from 0.0734 0.1214 0.0094 to 0.0756 0.1252 0.0097. "Its ad pack is empty" above is true of `common/ad` alone.
- **Boards on stadium 21.** The set is the home team's: PES's picture has team 708 at home, whose set is `bant`, and with it GF shows the same adverts at the same places.
  The end of `pes3dfw_const_srgb_bill.ps` (C) multiplies the lamps' grid (`bill_wrap_00`, G, 0.70 on average, mip bias 0.65) in twice and writes it as the opacity
  too; the mesh has the blended flag (0x10), and a lit panel (`led_bsm`, albedo 0.06) lies right behind. So from afar a board is 0.49 of its picture and 0.30 of the
  panel. GF had the grid once and no panel. PES against the old boards, over all adverts: 0.3 of ours plus 0.02, which no factor gives.
- **What is left there, OPEN:** all adverts are now 0.6 of ours, whatever their colour, the dark ones too. So PES's exposure is lower than ours on that picture, and everything it lights gets
  1.3 to 2.6 times our light: lit grass 1.7, shaded grass 2.0, crowd 1.6, the pink front 1.35 (G). The rig's data is the same as stadium 33's, where our light equals PES's
  to the digit. Settled by one capture of the running PES on stadium 21, fine, day: memory (the sky's matrices, the sun's row, the exposure) and picture of one frame.
- **Stadium 29's stands are too bright, OPEN.** With the exposure taken from the adverts (1.2 of ours), PES's walls get 0.1 to 0.3 of our light, stairs 0.45, level ground 0.9 to 1.2, and all of
  it is warmer. `st029.fpk` brings 24 MB of precomputed light (`.sse` `.vis` `.rnt` `.pat` `.puv` `.caw`: Enlighten); stadiums 33 and 21 have none (C, the packs). There PES's shade is
  bounced light behind occluders; GF gives every stadium the open sky. The boards' panel is 2.5 times too bright there for the same reason.
- **The hour of stadium 21's picture:** it is a video frame without PES's memory. PES takes the span by day or night and season, never by the hour.
- **The shade's colour there**, patches at the same places: R/G 0.50 in PES, 0.51 in GF; shade / far lit grass, G, 0.56 and 0.51. The larger gap above was measured before
  the grass ran to the boards, on other patches.
- **What would settle the boards:** one capture of the running PES on stadium 21, fine, day, with this install's adverts: memory and picture of one frame, a hoarding in view.
- **The grass beyond the pitch.** The mask in the pitch picture's B channel cuts only a mesh with the alpha-tested flag (0x80): stadium 29's pitch has it, 21's and
  33's do not (C, from the models), and their grass runs on to the boards, as in PES's picture of stadium 21.
- **Boards.** Two sets. (1) `common/ad/#Win/ad_stNNN_<kind>`, the stadium's own: not drawn; for stadium 33 all are empty packs, stadium 21 has none.
  (2) The hoardings, `common/bill/<set>/#Win/<set>`: drawn. Which set: `common/bg/model/bg/bill/config/config.xml`, the first line that fits stadium and home
  team (stadium 29: `4cc`; C, the captured match on stadium 33 has the 50 models of `4cc` loaded too). INF: `teamexclusion` is not followed.
  `pes3DFW_Constant_SRGB_Bill` (C): picture x SelfColor x intensity x the G of `bill_wrap_00` x exposure. Pictures: piece `..._left03_02` takes entry 2 of side
  2 in the pack's `bill_anime.json`. One stands 22 s, scrolls by its own height in 3 s, then the next of up to 8 stands (0x141AA65E0, 0x141AA5380). The clock is the
  drawing side's frame time (0x141A273A0), not the match's: it runs on in stoppages. Proven on PES's picture of stadium 29 (minute 95): its boards with lists
  of 7, 8 and 2 pictures stand at 6, 1 and 1, which one clock gives at turn 41, 17 minutes after loading, and GF at turn 41 shows the same adverts on every board in view. INF: GF's clock
  starts with the program, PES's when the boards are loaded. Intensity: the light rig's `modelIntensityBillNormal` (1,000 by day).
  INF, since the model's own 25,000 would burn out. Against PES's pictures (linear mean of one stretch, other adverts): stadium 29 0.18 to 0.17, stadium 21
  0.14 to 0.07: OPEN why.

## Occlusion (`godot/post/pes_ssao.glsl`, `pes_ssao_effect.gd`)

`SSAO_Noise_HighQuality`, `SSAO_BlurX`, `SSAO_BlurY` (C, instructions). It multiplies the whole lit picture before the transparent meshes.

- Three rings of 12 samples with radii R/2, R and 2R, at least 8 pixels wide; R = 0.2 m, growing to 3 m from 35 to 135 m away. A sample counts
  sat(cos to the normal - bias) x (1 - d^2 / r^2). Result: (1 - intensity x sum / 12)^contrast, at least 0.3.
- Radius 0.2, bias 0.03, intensity 2, contrast 0.4: `PluginAmbientObscuranceSSAO` (vtable 0x142A03B70) `+0x78` of the captured match (C).
- INF: that PES runs the high quality of its four; that the 32 at `+0x8C` is the blur's depth weight; the pixel scale cb5[10].x (half the picture's
  height x the projection's [1][1]). APPROX: solid unlit meshes are shaded too, PES draws them later.
- Its reach is a hand's breadth: contact under the feet, folds, arms on the body. An open pitch stays as it is.

## Shadows

- **Edge.** PES's filter is 8 taps within two texels, or the precomputed map (`SSLighting_Sun_PrecomputeShadow`); neither widens with distance, and the
  disk of the sun row, cb3[1].w, is 0 in the capture. GF had given the sun a 2 degree disk.
- **Who casts.** The first two bytes of an fmdl mesh record are flags. Read off 38,000 meshes of the install: shadow bit 0x01 is on painted shadows, eye
  occlusion, head shells and sky boxes, so it means "casts none"; alpha bit 0x20 two-sided, 0x80 alpha test, 0x10 blended.
  Confirmed on PES's own pictures of stadium 21: the white referees (packs `k992x`, all meshes `01`) stand in the sun without a shadow, the men beside
  them have one. So most men of team 757 rightly cast none: their bodies are `05`, the outlines and antiblur layers `01`.
- Stands are one-sided and still stop the sun from behind. Inferred: drawn so, GF's shadow on stadium 21 is PES's solid band; otherwise it has holes.

## Unlit materials (`fox3DFW_*_NDR`)

`fox3dfw_constant` multiplies its colour by the exposure (cb2[23].z), the `_NDR` shaders do not: they write display values. `fox3DFW_Constant_NDR`
also uses its texture (`Base_Tex_LIN`) without the sRGB decode. GF exposes the frame later, so `pes_constant.gdshaderinc` divides by the exposure, which
`PesPostEffect` publishes as the global `pes_exposure`. Before, they came out black: the wings and panel of man 72110 (boots pack k0602), the club
discs of 74902 and 74906, sky boxes.

Those parts hang on bones that neither PES's skeleton nor the pack's has (`props_bone`, `dsk_markerp`). They stay at the man's place, as PES's stadium 29
frame shows; GF had put them on the nearest joint.

## A scene's metal: the cups and their stands (28-12-26)

The cups came out near black, with sharp white streaks. No material is missing: the Libertadores cup (`cup_club_south_hi.fmdl`, `fox3DDF_GGX`) has its
base, normal, specular and metalness maps bound, its base colour averages 0.55 and its metalness 0.82 (sRGB values of the files). `cup_club_eur_hi`,
`cup_int_hi` and `cup_knm_hi` name the same four maps under `fox3DDF_GGX`. `MatParamIndex_0` is not read for shading model 1.

A metal has hardly any colour of its own, so it is what it mirrors (`pes-re-shaders.md` 2.3). PES mirrors the baked `.rpd` cubes on every deferred
pixel (`ReflectionProbe_ParallaxCorrected.ps`, `pes-re-lighting.md` Part B 6; the renderer is `ReflectionProbeRenderer`, named at VA `0x1402023a9`).
GF mirrored Godot's probes, rendered at run time.

| Term, shading model 1 | PES | GF before | GF now, a scene's metal |
|---|---|---|---|
| Sun, sky, `1 - m` on the diffuse, `lerp(1, albedo, …)` on the sun's gloss | 2.3 | the same | the same |
| Cube | the light rig's baked `.rpd` | Godot's run-time capture | the baked `.rpd` |
| Outside every probe's box | the probe over all | nothing (its box is 1 m, the sky mirrors nothing) | the probe over all |
| Fresnel and colour | split-sum table, F0 `0.04 + 0.96 m`, then albedo | Godot's, F0 the albedo | Godot's, F0 the albedo |
| Times the specular map (`GB2.y`) | yes | no | yes |

Meshes of a scene's objects drawn with a `pes_ggx*` shader go on layer 19, which Godot's probes leave out, and take the baked cube as `RADIANCE`.
Stadiums, men, and whatever is not metal keep Godot's probes. A stadium without baked cubes keeps them for the scene's metal too.

Seen in a software-rendered still (stadium 33, 40 frames): the cup near black as in the film with Godot's probes, silver when given the sky to mirror.
On film (stadium 29, the entrance of a final, the same pictures before and after): near black with Godot's probes after hundreds of pictures too, silver with the baked cubes.
OPEN: why Godot's capture gives nothing there; a picture of PES beside it.

## Stadium 33, the stadium of the captured match

- The white and blue area behind the far touchline is the mod's own water: mesh `Water` of `st033_center1.fmdl`, texture `st033/.../water.ftex`, a pale
  blue pattern with white veins. The trees are `leaves.ftex` and `brush.ftex`, nearly pure green.
- The pitch is olive because of the light: 17:30 on 6 March, red 1.4 times green. Its R/G is 0.59 to 0.62; PES's own frame of stadium 21, under the
  same light, has 0.60.
- The capture holds no picture: every GPU mapping is a hole in it. So stadium 33 is compared by numbers only.

## Open, the largest first

1. **Shade is too dark**: 0.36 of the lit grass, PES 0.49. The sun and sky values alone give 0.42. Not explained. Next: the floor cb3[7].x (0.25 in the
   capture), which the sun pass applies to its specular only, and light bounced from the stands.
2. **Occlusion**: done, see below. Left out: PES's 2x2 filter in the noise pass, and `SSAO_TemporalAA`.
3. **The sky where the sun is down** (19 rigs at latitude 45, longitude 90): PES gives the sky only `moonLux`, GF a full sun. Done alone, that would turn
   the sky black wherever the stadium brings no sky of its own, because GF does not draw PES's sky dome. Next: draw `sky_dome.fmdl`, then correct it.
4. **Ad boards** are not drawn; see stadium 21 above.
5. The stripes; the black wedge beside the goal line.

## Against PES's own memory (26-12-26)

Ten captures of PES 2021 (stadiums 29 and 54, day and night, dry and wet, the walk-in and play), each a picture and the memory of the same second. The state of the
exposure is `*(*(0x1437C9238) + 0xA0)`: +0x4C4 EV, +0x4C8 least, +0x4CC most, +0x4D0 compensation, +0x410 the metered mean. A picture is multiplied by
2^(EV + compensation): the limits hold for EV alone, the compensation comes on top. 0x141A00DA0 reckons so, and the menus' rig proves it: limits 0 to 0,
compensation -7.1. What is compared here is the light before that, a picture's linear colour x 2^-(EV + compensation).

- **Lamps.** A spot's lumens are spread over its cone: / pi / (2 pi ((1 - cos penumbra) + (cos penumbra - cos umbra) / (1 + exponent))). 227 of 227 lamps in dry
  weather and the twenty pitch lamps in rain have PES's strength to its last digit; before, they were 16 to 72 % too strong.
- **The sky's light** on the stands and through the probes is the SH row x `daySkyAmbientScale`. `skyLightLuminanceScale` goes to the exposure meter only
  (0x141683A70 -> +0x4A8 -> 0x141805840); it had made stadium 54, and 29 in rain by day, 2.5 times too dark in the shade.
- **Two exposures.** Scenes have the `demo...` limits and compensation, play the `game...` ones; the walk-in's and play's in memory are those of the file.
- **Haze.** PES's height fog takes 1.4 % at 70 m and adds next to nothing. Godot's aerial perspective had put 1.4 % of the sky's light there.
- **The sun's shadow** reaches everywhere: PES takes the darker of its cascades and of a map of the whole stadium made once (`SSLighting_Sun_PrecomputeShadow`, t4).
  Here the fourth split covers the stadium.
- The sun's colour was right: the same three numbers at 132 places of PES's memory.

| in play | exposure (EV + compensation) PES | ours | grass PES (R G B) | ours |
|---|---|---|---|---|
| 29 wet night | -7.67 | -7.68 | 28 49 5 | 29 47 5 |
| 54 wet night | -8.14 | -8.23 | 35 59 6 | 35 55 7 |
| 54 dry night | -9.06 | -9.03 | 63 113 14 | 59 102 9 |
| 29 dry night | -9.00 | -9.25 | 40 70 8 | 47 77 8 |
| 29 wet day | -9.91 | -9.80 | 96 184 24 | 94 171 20 |
| 54 wet day | -10.44 | -10.38 | 120 237 31 | 117 221 26 |

**The meter** (27-12-26; three captured frames, stadium 14 by day and 29 by night, each step against PES's own texture):

1. A quarter of the picture, 4x4 pixels a point (`0x141805840`).
2. 128x128 points of that, each one texel, nothing averaged. The rectangle is the whole picture less half a texel. Where the depth is empty the point counts as the sky's
   number x the exposure, whatever is seen there: `0.2821 x luminance of the .atsh row's even part x daySkyAmbientScale x skyLightLuminanceScale` (`0x141683A70`, viewport +0x4A8;
   1130.47 at 17:30, 450.8 at 18:00).
3. 32x32 of those: a quarter of the four points around a corner and three quarters of the four around the next corner to the right, with the sampler going over the edge
   to the other side. So a quarter of the points in each direction is never looked at in full.
4. The CPU (`0x141683610`) averages `log(x + 2)`, each at most the rig's `MaxLuminanceValue` (32, never reached), and takes `exp(mean) - 2`.

From PES's raw picture this gives 0.1757 where its memory held 0.17499. At stadium 14's kick-off PES rests at EV -7.95 to -8.00; ours -8.02, before -8.57.
Killed: "the meter sees the picture cut off at 1". It is the logarithm that keeps bright spots small, and the sky counts by its number.

**Which exposure is in force** PES says itself: `0x1419C9320(0 play, 1 scenes)`, given by `0x141E9DC70` with every change of view (its table's +0x6C is 2 for play). In the running PES
it changes in the same frame in which the match's owner goes to state 0x10; replays have play's. The EV itself goes on from where it was.

| walk-in, dry night | exposure PES | ours | stand by the lamps PES (R G B) | ours |
|---|---|---|---|---|
| 29 | -9.15 | -8.81 | 122 137 148 | 116 124 136 |
| 54 | -9.42 | -9.48 | 164 286 463 | 166 259 347 |

The grass seen flat was 0.7 of PES's: the composition's sheen for shading model 3 was missing (`pes-port-MatchGrass.md`).
OPEN: the sky 0.75 in blue at 54.
Killed: clouds (both halves of the sky table are the same in all 116 files); colour tables (the rig names some for evening, cloud and scenes, but the mean PES meters
is the mean on the screen, 1.00 to 1.10 with the display on it); lamps that cast shadows (none does).
