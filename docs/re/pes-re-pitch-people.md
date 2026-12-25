# PES 2021: the people round the pitch, and the fans' banners

Compared with PES's own frames of stadium 54 (night, fine; walk-in and play, same captured memory): every steward, walker,
photographer, the TV cart and the crane stand where PES has them, in its clothes. What differs is in section 6.

Read off this install's own packs (the user's PES21_ROOT, never committed). **OBS** = observed in the files.
**INF** = inferred, with confidence. **OPEN** = not known.

## 1. The packs

- **OBS.** `Asset/model/bg/stNNN/staff/#Win/staff_stNNN.fpk` + `.fpkd`, and a `_cl` twin. 58 stadiums have them.
- **OBS.** A second pair, `stNNN/scarecrow/#Win/scarecrow_stNNN[_cl].fpk/.fpkd`, holds everything that stands still; about
  half of the people in sight are here. st054: 93 `StadiumModel`s of unskinned meshes: seated photographers (`so_cam_*`),
  TV cameras as base and head with their crews (`so_tvcam_*`), chairs, and per side one mesh of people and equipment baked
  together (`st054_sc2018_{front,back,left,right}_others`, `*_stand`, `dir_bench`, `dir_demoRoute`). Photographers and camera
  heads are linked to turn after the ball, each with its own range and speed; two `StadiumTexture`s give the bibs the aliases
  `staff_bsm00`/`03`.
- **INF (high), from the files' names and contents:** `_cl` is the Champions League presentation (its fox2 files are
  `stNNN_2018_CL_*`; the cameramen wear arm bands, `*_bandA/B`, for the bibs of the other; a few cameramen and ball boys
  stand up to 0.6 m elsewhere). Nothing differs for weather or night. An exhibition match takes the plain pack.
- **OBS.** The `.fpkd` holds six fox2 files; the `.fpk` their models, clips and rigs.

| fox2 (`stNNN_2018_common_*`) | men (st054) | "kind" | clips | turns after the ball |
|---|---|---|---|---|
| `steward` | 36 stewards and police | 10 | `staff_idole00`, `02` (two groups, standing) | no |
| `steward_sit` | 8 ball boys (`st_jersey_ch*`) | 10 | `staff_idole01`+`06B`, `07`+`05` (seated) | ±45°, 45°/s |
| `walk` | 10 walkers (`gu_*`, `st_blou`, `st_flee`) | 10 | `staff_walk00` | no |
| `coach` | 2 coaches (`st_coach2018A/B`) | 11 | `staff_coach00`, `01` | no |
| `cam00` | 18 cameramen (`ca_*_bib*`) | 9 | `staff_cam00` | ±60°, 55°/s |
| `crane` | 2 camera cranes (`pr_tv05crane2`) | 12 | `crane_cam00`, `01` | no |

- **OBS.** Entities: `StadiumModel` (`modelFile`, `transform` → `TransformEntity`, `kind`, `direction` = the side of the
  pitch: 0 main (+z), 1 back (−z), 2 left (−x), 3 right (+x)); `StadiumAnime` (`models`, `animeFiles`, `sklFile`,
  `anmSklFile`, `rigFile`, `animationGroup` 0/4/5/6/7/8/9); `LimitedRotatableObjectLinks` (`links`, `maxRotDegreeLeft/Right`,
  `maxRotSpeedLeft/Right`); in `cam00` a `StadiumTexture` that gives material `m_ca_blou_bib` the alias `staff_bsm00`
  (**OPEN:** what PES puts there; drawn with the model's own bib).
- **OBS. fox2 StringMap items are padded to 16 bytes** (a link's element is 8 + 32 bytes, 48 apart).

## 2. Models and clips

- **OBS.** Men: 17 bones (`mob_high.skl`, the hand and the leg are the last bone of a limb: no fingers, no feet),
  1,700 to 3,600 vertices, 1 to 3 materials of the ordinary stadium kind; textures in `common/staff/common/sourceimages`.
- **OBS.** The `.skl` binds the arms 45° down (the models' pose); `*_anim_skel.ask` rests them level (the clips' pose).
  The clips do not move the mover; the hips' track carries the place (a walker goes 7 m and back).
- **OBS. `.frig` unit types** (layout: pes-re-collision.md 2). `mob_high`: the hips type 7 (turn + place), every other
  bone type **2: its quaternion is the bone's turn in model space** (checked on the clips: composed as local turns the
  standing men hold their hands at their faces; as model turns they hang by the hips and the cameraman's are at his
  camera). The crane's joints are type 4, the players' rotation unit: local.
- **RE-APPROX.** Render pose → clip pose is not read from PES; the limbs are aligned the way the players' are
  (`src/rig/rig.cpp`): shortest arc for the upper bone, then the elbow's hinge (the limb's common bind z). The men have no
  foot bone: the shin keeps its bind to the thigh.

## 3. What plays when

- **OBS.** A scene's Env record switches groups on and off. Its u8 flags from +0x82 are `DemoPlayEnvData`'s, in order; the
  first 26 fill the 156-byte record: `stadiumDisp`, `stadiumBill{Main,Back,Left,Right}`, `CornerFlag`, `Cheer`,
  `CameraCrane{L,R}`, `Stand{Main,Back,Left,Right}`, `Cameraman{Main,Back,Left,Right}`, `Others{Main,Back,Left,Right}`
  (the exe's names), `Coach`, `Bench`, `EntranceRoute`, `DemoParts`, `BackGroundParts`. `pes_match` hands them on
  (`pes::MatchShown`). The 76 Env cut files of the install give coherent patterns with this alignment; this walk-in's mask
  (`Cheer`, `CameraCraneR`, `StandMain`, `CameramanMain`, `DemoParts`, `BackGroundParts`) is that of `ent_010` / `ent_011`.
- **INF (high), from the files:** `demoGroup` names the flag: 1 `Bench`, 2 `EntranceRoute` (the men on the players' way),
  3 `Stand`, 4 `Cameraman`, 5 `Others`. Coaches (kind 11) and cranes (kind 12) take `Coach` and `CameraCrane`.
- **INF (medium, and see 6):** the four of a kind are by side, in the files' `direction` order.
- Out of a scene, everybody is shown.

## 4. Not read yet (marked RE-APPROX in `src/gdext/pes_staff.cpp`)

- How PES starts and offsets the clips, and which of a group's two clips a man takes. Ours: the men of one `StadiumAnime`
  take its clips in turn and are spread evenly over them; 30 frames a second.
- What `LimitedRotatableObjectLinks` turn after. Ours: the ball.
- Which competitions take the `_cl` pack.

## 5. The fans' banners and the boards at the foot of the stands

- **OBS.** They are of the same kind of pack: `stNNN/cheer/#Win/cheer_stNNN_h_a{1,2}.fpk/.fpkd`, one `StadiumModel`
  (kind 3) a side and tier, meshes along the walls (st054: z ±43 to ±88, x ±75 to ±132, lower tier 0–9 m, upper 19–26 m).
- **OBS. Their textures are placeholders.** `stNNN/sourceimages/tga/banner_dumy_bsm` (128×128) names the atlas' slots:
  for home (red) and away (blue) each `B1 B2` (4:1), `A1 A2 A3` (2:1) and `C1 C2 C3` (6:1); `banner2_dumy_bsm`: home 1–4,
  away 1–4 (4:1).
- **OBS. PES composes the atlas at run time** from `common/cheer/sourceimages/`: `banner_pattern_01..04` (cloth patterns,
  in alpha), `b_txt_{b,w,x}NN` (512×256, ready slogans) and `bN_txt_*_partN`, `name0N` (an alphabet for the team's name),
  the two teams' colours and emblems. The 4cc install puts its slogans into those files.
- **OPEN.** The composition (which piece, colour and pattern goes to which slot) is code in the exe. Nothing is drawn for
  the banners, upper tier and wall round the track, until it is read.

## 6. What still differs from PES's frames

- The walk-in draws the photographers of the left end (x −58, z +23 to +34, `direction` 2) that PES's frame does not; only
  their bags are there. Its mask switches `CameramanMain` off, so either the side of a man is not his `direction`, or PES
  drops them by another rule. **Next:** the exe's use of `m_stadiumCameramanMain`.
- The dugouts' roofs are see-through, PES's are milky.
- No banners (5). The clips' phases differ (4).
- A few non-finite normals in the staff meshes are drawn as zero (eight warnings at load).
- Frame cost is not measured.
