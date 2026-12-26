# MatchPeople: how PES dresses the 25 men, read in its match (23-12-26)

Tags: C = read in the capture or in the instructions; INF = inferred; OPEN. Capture: `live2/pid1916686/seq28042`.
Code: `pes::MatchPeople` (`src/pes/match_frame.hpp`), `ReadPeople` (`apps/pes_match.cpp`), `PesCharacterBuilder.build_player` / `build_official`.

## 1. Where it is (C)

| what | where |
|---|---|
| the four kits | `*(*0x1437F5C08 + 8)` = `draw::util::Uniform::Impl` I: kit ids at `I+0x10`: home, home keeper, away, away keeper. Id = team << 14, keeper << 7, index |
| the teams' competition codes | `I+0x20`, `I+0x24`; the officials' kit asks with the code when both are equal, else with 0xFFFF |
| shirt number | man `+0x7C` |
| appearance | `*(*0x143705E10 + 0x60) + 0x50910`: 72-byte records sorted by player id (`pes::AppearanceRecord`): boots, gloves, sleeves, socks, tail, skin |
| print name | `*(*0x143705E10 + 0x48) + 0x30`: 0x17C-byte player records sorted by id, the name at `+0x45`, 61 bytes |

Checked against the 25 live `UniformUnit`s: number, glove, socks, tail and sleeves of all 22 players agree, and so do the names compared; one man
whose stored name has 2 bytes has an empty one live (OPEN).

- **Sleeves.** Body `+0x08` bits 8-9 are a long-sleeved top under the shirt. With it the shirt's own sleeves are short (0x141AD9810). The top
  itself (`common/inner*.fmdl`) is not drawn: its colour comes from a table not decoded yet (OPEN).
- **Gloves.** The glove id is the record's, for keepers and players alike; the glove pack takes the place of the bare hands. A glove whose `arm_mat`
  names a texture of its own keeps it: the officials' live gloves bind the body's, not the arm skin.

## 2. The officials (C)

- Ids: man `+0x20`. Face `face/real/referee%03d`, boots and gloves `k/g(9900 + id)`, long sleeves, short socks, shirt in, no shirt part.
- Kit: 0x141EA2160 names `referee_<category>_<n>.bin`; n is 0x14152B2C0's pick (the colours of `RefereeColor.bin` against both teams' shirts). PES
  keeps no copy of n, so `pes_match` calls the translated 0x14152B2C0 once. Its answer is DEF_2, and `referee_2` is the only officials' texture loaded
  in the capture. It needs `pow` (import slot 0x1425301E0). 3,000 frames after it equal the recording made without it.
- Watch: `common/referee_prop.fmdl`, all three. A mod can make anything of it: here it is a ring on the ground, its vertices on the bone `static`,
  the render skeleton's root at the man's feet (INF: never animated).
- Flag: each assistant has four `CharacterClothPropUnit`s (open and closed, left and right); `+0xB4` = visible, 1 only for the open flag in the left hand.
  Its world matrix is the left hand's skinning matrix times the hand's rest rotation in `body.skl`, its bones rest as in `referee_flag.skl`.
  The left hand's finger pose is `hatanigiri` (`pes-re-animselect.md` 11).

## 3. OPEN

1. The flag's cloth is stiff: PES simulates it (`CharacterClothProp`, vtable 0x142AB71D0).
2. The flag stays in the left hand: the event that moves it (`TYPE_REF_FLAG_L/R`, `+0xB4`) is written by the drawing, which does not run here.
   Whistle, cards, notes and pen wait for the same events.
3. The captain's armband (unit `+0xD4`) and the accessory slots (inner top, high neck, tape).
4. In the capture the hand of the drawn body is up to 7 cm from the animation's joint. Not explained.

## 4. The fans' banners (C unless said)

`src/pes/banner.cpp`, `PesStaff::add_banners`. Compared with PES's frame of the same moment (capture `54nf_play`): every banner along
the far side hangs where PES's does with the same words, colours and crests. Ours are a little paler than PES's, as is the whole
upper wall behind them (the stadium's picture, not the banners').

**What hangs.** `stNNN/cheer/#Win/cheer_stNNN_h_a1.fpk`, one `StadiumModel` a side and tier, is what PES had loaded in every capture
read (its path stands in the match's stadium descriptor). `_h_a2` is the same walls with the left half taken by the away team; what
picks it is OPEN. The meshes' materials `banner_shader` and `banner_shader2` name placeholder pictures (`banner_dumy_bsm`,
`banner2_dumy_bsm`); PES puts its composed atlas in their place.

**Composed by** 0x1419E95A0, one object a picture (ctor 0x1419E8E00, parameters from the stadium's set-up message, 0x1419AF7C0):
pictures of `common/cheer/sourceimages/` drawn by their alpha into a canvas cleared to white, home into the upper half, away into the
lower.

- **Colours:** the two of the team record (`+0x444`, r g b twice), each channel `round(c * 0.7451) + 40` (0x1419C1140). Read in the live
  banner object's team block and in the records of both teams.
- **Lettering:** by the luma of the first colour (0.2125, 0.7154, 0.0721): from 0.5 up the dark set `b` and grey 40, below it the light
  set `w` and grey 215.
- **`banner` (1024x1024, slots B1 B2 A1-3 C1-3):** `banner_pattern_01` in the first colour, `_02` in the second, `_03` in the grey,
  then `b_txt_xNN` and `b_txt_{b|w}NN` as they are, then the crest (`common/render/symbol/flag/e_<team>_r.png`) five times: 128 px at
  (898, 0), (578, 128), (258, 384), (898, 384) and 108 px at (76, 384) of the team's half.
- **`banner2` (512x1024, slots 1-4):** the half filled with the first colour, then `b2_txt_{b|w}NN_part0K` in four 512x128 rows. PES takes
  1024x256 texels of each whatever its size (0x1419EAFEC), so this install's 256x64 words stand 4x4 times in a slot, as in its frame.
- **NN** is per team, 3 for both in every capture read. INF: read from the match's environment `+0x4C` and `+0x50`, the writer of the
  message's two numbers is not traced. A match whose banners show another set would settle it.
- **OPEN:** a team with four names of its own (edit data) gets them lettered from `name0K` instead of the `b2` words (0x1419E95A0, the
  glyph table at 0x142A97C40); no team of this install has any. Flag-shaped crests (type 1 and 2) are cut differently by PES.

**Cost.** GPU at 1920x1080, the kick-off view, 300 frames: 16.1 ms with the banners, 16.9 ms without, so under what this run can see
(8 walls). The atlases are composed once, at the start of the match.

## 5. Found while comparing frames (C)

- **The puddles' mask** is read by the mesh's third texture space (`TEXCOORD2` of `pes3ddf_puddle_ggx_decal`), which spans the pitch
  once; we read it by the first, which tiles the ripple maps, so the water lay as specks. Now the puddles beside the pitch lie where
  PES's do (stadium 54, rain by day, capture `54dr_w1`): the mean grey of three puddles, scaled by the dry pad's to the same
  exposure, is within 7 % of PES's. What it mirrors: section 8.
- **The stadium's models go by hour and weather:** `stNNN_{d,n}{f,r}.fpk`. We always took `_df`, so a night had the day's glass and
  a rainy day none of the wet ones. Snow has no pack of its own and takes fine's.

## 6. The clips' phases of the people round the pitch (C unless said)

Read in the captures from the bone matrices of the drawn men: `StadiumAnimeImpl` (vtable 0x142A8EEB0), its models at `+0x30`
(count `+0x28`), a model's 17 matrices at `+0xE0`; one `cobra::And::GenAnimControl` for each `StadiumAnime`.

- All men of one `StadiumAnime` have the same pose, to the bit of the printout, in every group of stadium 54 (10, 17, 18, 19, 4 men).
- One clock for all animes, from frame 0 of every clip: in play (`54nf_play`, `54nr_play`) the walkers, standing stewards, coaches
  and cameramen fit their clips at frames 4189 and 4409 modulo each clip's length (hips within 8 mm; the bones' turns between
  the two captures within 0.1 to 4 degrees), and at the start of a walk-in every clip stands at the same frame (120, 97).
- So `PesStaff` plays one pose per clip, from the match's start. We spread the men over the clip before: invented.
- RE-APPROX: 30 clip frames a second; PES's rate is not read.
- OPEN: an anime with two clips (the seated ball boys, the crane). Neither clip alone nor the two one after the other fits the ball
  boys' two captures (8 to 40 degrees); ours plays the first.

## 7. The painted centre circle of stadium 29 (solved 26-12-26)

PES's paint was nearly white light brighter than ours, wet and dry. The cause is in the paint's G-buffer, not its colour:

- `fox3ddf_blin_decal` writes metal 1 (`o2.z`), by the colour's alpha. The decal pass's blend state (in a captured match's
  memory: write masks RGB, RG, RGB) keeps the grass's shading model, translucency and sheen weight.
- `SSLighting_Sun` reads F0 = 0.04 + 0.96 metal for shading model 3 too. On paint at alpha 0.5 that is 0.52, thirteen times
  the grass's: a white sheen of the lamps, the sun and the sky.
- The albedo is mixed as the G-buffer holds it, encoded; mixed in linear light it comes out a quarter brighter.

Ported: `godot/shaders/pes_pitch_paint.gdshader` (the Blin decals of a pitch) and the same F0 on the 3D blades. Paint over
grass (green, each against the grass box beside it, ring / line), play views:

| | PES | before | now |
|---|---|---|---|
| 29 dry night | 3.0 / 6.2 | 2.3 / 4.3 | 3.2 / 5.6 |
| 29 wet night | 3.4 / (clipped) | 1.8 | 3.5 |
| 29 wet day | 3.3 / (clipped) | 2.3 | 2.9 |

Not ruled in: the branch of `DR_VolFog_TppTonemap` for GB2.w 200/255 (stadium 29's pitch has `MatParamIndex_0` 200, but
`pes3ddf_pitch_2020` writes the sheen weight to GB2.w and never that number, and painted grass stays shading model 3, which the
branch leaves alone). Shortcut: the painted pixel's normal is the paint's, not a mix.

## 8. PES's reflection probes (C unless said)

`light_stNNN_a{f,r}.fpk` holds a `.rpd`: a BC6H cubemap for each probe of the light rig and each time span, keyed by the low 48
bits of `StrCode64` of the probe's name and of the span's (`src/pes/rpd.cpp`; radiance / 2^12). No second rendering is needed.

- **Puddles:** mirror these cubes now (`pes_mirror.gdshaderinc`): the foremost probe whose box holds the place (`RP_Pich`, priority
  10000, covers the pitch and its sides), the ray followed to the box as `ReflectionProbe_ParallaxCorrected.ps` does. RE-APPROX:
  Schlick's Fresnel for PES's split-sum table. Against PES (stadium 54, rain by day, held frame): three puddles over the dry pad,
  grey: PES 1.36 1.38 1.32, ours 1.67 1.33 1.38 (with Godot's own probes: 1.43 1.28 1.24, at an unsettled exposure).
- **Glass: tried and not kept.** With the cube of the probe at the place (`RP_F_Stnd`) and `pes3dfw_glass3`'s Fresnel,
  `ReflectionIntensity` and mask, the dugout roofs hardly changed, and the tunnel's cover went milky white where PES's is nearly
  clear (twice PES's brightness over the pad beside it). PES's shader has the same terms, so which cube it binds for the forward
  glass, or with what share, is OPEN; a GPU capture's `t11` for that draw would settle it. The glass mirrors Godot's probes as before.
- **The bright dome before the camera (54dr walk-in)** is `st054_canopyglass_dr` (`front1_dr`, `pes3DFW_Glass3_NrmUV`): base colour with alpha 0.1, mask plain white, `ReflectionIntensity` 1. All of its shine is the mirror: with the mirror
  and its Fresnel cover taken out, ours is close to PES (light R G B on two patches: PES 36 62 48 and 34 58 47, ours 41 72 51 and 35 64 46, with the mirror 109 182 247 and 128 211 297). With the mirror empty and the Fresnel
  cover kept it is 36 62 44 against PES's 36 62 48. The dugout roofs and the tunnel's cover say the same, so a stadium's glass mirrors nothing here (`mirrors`, INF from three
  panes); why PES's `t11` adds nothing there is OPEN.


Cost: GPU 24.02 ms with the cubes, 24.05 ms without (54dr_play, 1920x1080, 300 frames): nothing this run can see.
