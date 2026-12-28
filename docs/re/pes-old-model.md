# The models of PES 14 to 17: `.model` and `.mtl`

`pes::ParseOldModel(model, mtl, pes21Pose, error)` (`src/pes/old_model/`) reads a `.model` with its `.mtl` into
`pes::Fmdl`, so the builder takes it like a PES21 `.fmdl`. PES17's `face.xml` says which `.mtl` goes with which model;
that is the caller's part.

Layout knowledge: 4cc-studio's `pes_model` crate and the pes-model Blender add-on (see NOTICE). Numbers below were
measured on the owner's PES17 and PES21 installs unless marked otherwise.

## 1. `.model`

Either plain or in the WESYS wrapper (zlib). All numbers little-endian.

Every table in the file is a **record array**: `u32` offset of the first record (from the array's start), `u32` record
count, `u32` record size, then an optional header up to the first record.

| at | size | what |
|---:|---:|---|
| 0 | 8 | `MODEL\0\0\0` |
| 8 | 4 | 16 |
| 12 | 2 | 0 |
| 14 | 2 | version: 19 (PES17's shadow model: 17) |
| 16 | 4 | 9 |
| 20 | 4 | flags |
| 24 | - | record array of 11 `u32`: where each section starts, counted from offset 24 |

| section | what | read |
|---:|---|---|
| 0 | bone data: the matrices and the bone groups | yes |
| 1 | geometry | yes |
| 2, 3 | annotation strings and records (mesh names) | no |
| 4 | meshes | yes |
| 5 | bone names | yes |
| 6 | material names | yes |
| 7 | model bounds, level-of-detail parameters | no |
| 8, 9, 10 | cloth, material combinations, locators | no |

Offsets inside a section count from the section's start, unless said otherwise.

**Sections 5 and 6**: record array of `u32`, each the offset of a zero-terminated name.

**Section 0**: record array of `u32`, each the offset of an entry. An entry is a record array of 12-byte records
`{u32 offset (from the entry's start), u32 type, u32 count}`.
- Entry 0: one record of type 7 per bone, in the order of section 5: a 3x4 `f32` row-major **inverse bind matrix**.
- Every further entry: one record of type 1: `count` `u16` bone numbers, a mesh's bone group.

**Section 1**: record array of 16 or 20 bytes `{u32 1, u32 vertex set, u32 face descriptor, u32 0, [u32 extras]}`.
- Vertex set: record array of one `u32`, the field table.
- Field table: record array (8-byte header: cloth, 0) of 20 bytes `{u32 data, u32 type, u32 format, u32 count, u32 0}`.
  A geometry without vertices may name its `data` past the end of the file (six faces of `4cc_40_faces.cpk`).

| type | what | format |
|---:|---|---|
| 2 | position | 5 (`f32` x3) |
| 3 | normal | 5 |
| 4 | colour | 9 (`u8` x4); not carried: `Fmdl` has no vertex colour |
| 7, 8, 9 | texture coordinates 1 to 3 | 4 (`f32` x2) |
| 10 | texture coordinates 4 | 4; not carried |
| 15 | vector along -v (Konami) or along +u (4cc exporter), see 3 | 5 |
| 16 | vector along +u (Konami) | 5 |
| 17 | bone weights | 4, 5 or 6 (`f32` x2 to x4) |
| 18 | bone numbers in the mesh's group | 8 (`u8` x4) |

- Face descriptor: record array of one 24-byte record `{u32 indices, u32 1, u32 format (1: u16), u32 count, u32 levels,
  u32 ranges}`. With `levels` above 0, `ranges` holds `{u32 start, u32 end}` per level; the first is the nearest.

**Section 4**: record array of 20 or 24 bytes `{i32 geometry, u32 group array, u32 annotations, i32 material, i32
locator, [u32 editor data]}`. `geometry` and `material` point at a record of section 1 and 6, **counted from the start
of section 4** (so they can be negative). `group array` (from section 4) is a record array of zero or one `i32`, again
from section 4, pointing at a bone-group entry of section 0.

## 2. `.mtl`

A part is hidden with an empty `<materialset>` (501 of the install's `.mtl`) or one that names other materials: a mesh
whose material the `.mtl` does not hold is left out, as is a mesh without faces (INF: that PES17 draws nothing there is
not read in its program). `ParseOldModel` takes two `.mtl` written one after the other, the first material of a name
winning: a `face.xml` lists a team's shared model with a `./materials.mtl` that holds only the face's materials, and the
model's own folder has the rest (`docs/re/pes-old-looks.md`). A `.mtl` without its `</materialset>` is refused as cut
short (every non-empty one of the install has it).

XML: `<materialset>` of `<material name shader>` with `<sampler name path ...>`, `<state name value>` and
`<vector name x y z w>`. The install has 11000 of them; 19 are not well-formed XML (stadiums: mismatched closing tags),
so only opening tags are read. A material the model names and the `.mtl` lacks is an error naming it.

Texture paths are kept as written (`./x.dds`, `model/character/...`, `%SYS_ZERO`): 63958 of the install's start with
`./`, 16320 with `model/`, 258 are a bare `%SYS_...` name. None has a backslash.

## 3. Space, winding, tangents

- **Space**: the same as `.fmdl` and `.skl` (y up, metres, +x the man's left, +z his front). Every bone's inverse bind
  matrix inverts to the `.skl`'s bind.
- **Meshes**: one `.model` mesh is one `FmdlMesh`. Nothing is split: `FmdlMesh` has no limit of its own on vertices or
  bones beyond the file's (`u16` vertex numbers, `u8` bone numbers).
- **Winding**: a `.model`'s triangles run counter-clockwise seen from outside (582k faces measured, all), an `.fmdl`'s
  clockwise (67k faces of `common_package.fpk`, 99.9 %). The second and third index of every face are swapped.
- **Tangents**: PES21's `.fmdl` tangent runs along +u of the first texture coordinates (98 %), and `w * cross(n, t)`
  runs against +v (98 %). A `.model` has no `w`. In Konami's own files field 16 runs along +u and field 15 along -v;
  the 4cc exporter writes only field 15, along +u. So the tangent is field 16 where there is one, else field 15
  (99.1 % of the vertices measured then run along +u), and `w` is taken from the texture coordinates.

## 4. Rest pose

A `.model` carries its own rest pose (the inverse bind matrices). `ParseOldModel` compares it, joint by joint, with
`pes21Pose` (the install's `body.skl`, `hand_l.skl`, `hand_r.skl`), never a version number. A joint that rests more than
3 mm or 0.003 per rotation element elsewhere moves its vertices by `PES21 bind x the model's inverse bind`, weights
blended as the vertex is skinned. A helper, a face bone or a bone PES21 has not moves with the joint the engine skins it
with (`rig_names.hpp`), so it keeps its place on that joint. Weights are kept as stored (PES draws a vertex whose
weights add up to 0.7 at 0.7 of the size, and so does the builder).

### 4.1 PES17's body skeleton against PES21's

PES17 `body.skl` (70 bones, `dt32`) against PES21's (`common_package.fpk`):

| bone | joint distance, cm | rotation, degrees |
|---|---:|---:|
| `dsk_deltoid_l`, `dsk_deltoid_r` | 0.000 | 18.00 |
| `dsk_hem_o_l` | 0.084 | 0.00 |
| `dsk_hem_o_r` | 0.069 | 0.00 |
| `dsk_knee_r`, `sk_foot_r`, `dsk_foot_r`, `dsk_toe_r` | 0.02 | 0.01 |
| the other 62, all `sk_` joints among them | below 0.02 | below 0.5 |

PES17 stock arms, hands, face and uniform models rest in exactly this pose. Skin of PES17's stock parts against PES21's
of the same part (distance from each PES17 vertex to the nearest PES21 vertex, cm; the two meshes are not the same
topology), no re-binding:

| part, dominant bone | PES17 vertices | median | 95 % | max |
|---|---:|---:|---:|---:|
| arms (`arm.model` / `arm.fmdl`) | 1054 | 0.66 | 1.19 | 1.43 |
| - `sk_upperarm_l`, `_r` | 185 each | 0.75 | 1.13 | 1.37 |
| - `dsk_elbow_l`, `_r` | 37 each | 0.69 | 1.27 | 1.27 |
| - `dsk_forearm_l`, `_r` | 120 each | 0.49 | 0.96 | 1.00 |
| - `dsk_forearm_t_l`, `_r` | 185 each | 0.73 | 1.29 | 1.43 |
| left hand (`hand_l`) | 1870 | 0.34 | 0.71 | 1.04 |
| - `sk_hand_l` | 150 | 0.45 | 0.86 | 1.02 |
| - `dsk_forearm_l` | 139 | 0.54 | 0.85 | 1.04 |
| - thumb (`skh_thumb_*`) | 274 | 0.33 - 0.47 | 0.44 - 0.88 | 0.92 |
| - index, middle, ring, pinky (`skh_*`) | 1304 | 0.17 - 0.59 | 0.29 - 0.78 | 0.87 |
| right hand (`hand_r`), mirrored | 1870 | 0.34 | 0.71 | 1.04 |
| boots k0051 (`boots.model` / `boots.fpk`), as authored | 696 | 0.28 | 0.80 | 3.34 |
| - `sk_foot_l`, `_r` | 254 each | 0.28 | 0.81 | 1.03 |
| - `dsk_toe_l`, `_r` | 94 each | 0.29 | 0.65 | 3.34 |

**Boots** rest elsewhere: PES17's stock boots, like PES21's, are made on `boots.skl` (legs straight down; its bind equals
the model's to 0.000 cm), which is 10 to 11 cm and 7 degrees off `body.skl` at the foot. `ParseOldModel` finds that from
the matrices and moves them onto `body.skl`, where the builder binds a model that brings no skeleton of its own.

**The deltoid's 18 degrees**: PES17's stock shirt (`shirt_in.model`) already carries PES21's deltoid bind. Models made on
PES17's `body.skl` carry the old one; moving their vertices by the helper's own matrices would shift the shoulder by up
to 2.24 cm (median 0.24 to 0.31 cm, three models measured). They are not moved: the engine poses no helper bone, a
deltoid weight is skinned with the upper-arm joint, and that joint rests alike.

### 4.2 PES14 and 15

PES15's `body.skl` (4cc-studio's copy; no PES15 install on this PC) differs from PES21's in the arms: the elbow is bent
by 30 degrees (`sk_forearm_*`: 0.00 cm, 30 degrees) and the hand is 15.0 cm elsewhere. Models of PES15 are used in PES16
and 17 installs too, which is why the matrices decide. Its thigh, wrist and pectoral helpers are placed elsewhere as
well; following the joint, they do no harm. PES14: no skeleton or model to measure; the same rule applies.

A model that lists a weighted helper but not the joint it hangs on has nothing to say about that joint's pose and is not
moved. In the 247 exports and stock models looked at, 89 are like that, almost all for the shoulder, which rests alike in
every version (e.g. `dsk_clavicle_*` without `sk_shoulder_*`); the 14 that lack an arm or thigh joint have their helpers
where PES21's rest. Bones that rest at the origin say nothing at all about a pose (the 54 `ValveBiped.*` bones of the
export `his/.../hair_high_win32.model`): see 5.

### 4.3 Models without bones

88 models of the 4cc packs have no bones at all (stock PES17 has them too: banners, the boot editor's boots, the
referee's closed flag, the 2D face; none of those is a part of a man in a match). Where they lie says what they hang on:
- Those a `face.xml` lists as type `head` (22: headphones, hats, horns) are written around the origin, in the head bone's
  own frame: x up, y back, z to his right (`body.skl`'s `sk_head`, as `face.skl`'s). Headphones span 0 to 0.20 in x
  and -0.10 to 0.10 in z. `HangOnHead` moves them by PES21's `sk_head` bind and weights them to it; the builder calls it
  for parts of type `head`, and for a hair (three boneless hairs, written the same way).
- Those listed as `parts`, `part` or `uniform` (37) are written in the man's space (a ball, a door, a car at its place
  beside him). They stay there, bound to the body joint. INF: PES17's program is not read.

## 5. Bone names

PES17's names are PES21's. Of PES15's, ten are not in PES21 and are renamed: `dsk_belly`, `tip_belly` to `sk_belly`;
`dsk_chest`, `tip_chest` to `sk_chest`; `dsk_upperarm_{b,m,t}_{l,r}` to `dsk_upperarm_{l,r}`.

4cc models weigh parts that stay still to a bone no skeleton has, resting at the origin. 21 of the 219 export models do:
`dsk_static`, `sk_static`, `static`, `slider`, `nothing`, `dsk_heckback`, `dekinai_bone`, `arm_l`, `arm_r`, `back1`,
`Bone`, `ValveBiped.*`; every export bone PES21 lacks is one of these. Such a bone is named `static`, which the builder
never poses. PES17's own rule for a bone its skeleton lacks is not read (OPEN). A bone PES21 lacks that rests elsewhere
than at the origin keeps its name and place.

## 6. Shaders

The install's `.mtl` files name 56 shaders (61 spellings: some are written in both cases). Each takes the PES21
technique nearest to what it does; "blended" is `alphablend` 1, which PES21's opaque lit techniques do not do, so
such a material takes the decal technique.

States: `twosided` (1, rarely 2) to two-sided; `alphatest` to alpha-tested; `alphablend` to blended, with `blendmode` 1
(31 materials, glows of the stadium passages; INF) as added; `shadowcaster` 0 to no shadow. Not carried: `ztest`,
`zwrite`, and a sampler's `srgb`, filters and address modes.

**`alpharef` (OPEN).** A tested material cuts below PES21's fixed 64/255 (hair by PES21's own hair rules). Its own
reference goes along as the parameter `AlphaRef`, which nothing reads, because no rule found for it holds:
- PES17's own files pair `alphatest` 1, `alpharef` 254 with `alphablend` 0 (1198 hair, 36 hair-transfer and 1 basic
  material), never with blending, so it is not the usual two passes written in the states.
- Cutting where alpha is not above the reference cannot be what PES17 does with them: the stock faces' hair pieces
  (`hairparts_htShader`, `dt36`) have mid alpha over 23 to 81 % of their pictures, one under 0.5 % at or above 254. Drawn
  that way here, three of three men went half bald, and 71207 (a 4cc `Basic_C` hair at 254) lost a patch at the temple.
- PES17's hair and basic pixel shaders (`dt15`, `shader_bin/spack.bin`, `ps_3_0`) give the diffuse picture's alpha out
  unchanged and test none, so what compares it is state its program sets; the program is protected and was not read.

Samplers: `DiffuseMap` to `Base_Tex_SRGB`, `NormalMap` to `NormalMap_Tex_NRM` (PES17's maps hold x in alpha and y in
green, as PES21's do), `SpecularMap` to `SpecularMap_Tex_LIN`. PES17's face and skin maps hold specular in red and
roughness in green, which is what PES21 reads; its hair maps are grey (the roughness read is then that grey); the boot
shader's `_sr` maps are white with their one channel in alpha, so they are not bound. `RoughnessMap` and every other
sampler keep their names and are not read by any PES21 shader. `.mtl` vectors go along as parameters under their names;
PES21's shaders read none of them.

| shader | materials | blended | alpha-tested | became | pictures and numbers not used |
|---|---:|---:|---:|---|---|
| Basic_C / basic_C | 5582 | 794 | 3887 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | DetailMaterialMap, DetailNormalMap, RoughnessMap, DepthBias, EnvParam, HairColor, HairRimParam1, HairRimParam2, Reflection, Shininess, SpecularColor |
| LightMapG3 | 5499 | 1229 | 0 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | LightMap, MaskMap, EnvParam |
| Constant | 5160 | 5128 | 2049 | `fox3DFW_ConstantSRGB_NDR` | - |
| Hair / hair | 4954 | 2612 | 2339 | `pes3DDF_Hair2` | DiffuseMap2, Normal2, Mapping, DetailBump, HairColor, HairRimParam1, HairRimParam2 |
| Wrinkle | 4241 | 0 | 2 | `pes3DDF_Skin` | Normal2, Mapping, DetailBump, HairColor, HairRimParam1, HairRimParam2 |
| Overlay / overlay | 2451 | 2245 | 2162 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | Normal2, Mapping, DetailBump, RoughnessMap, DepthBias, HairColor, HairRimParam1, HairRimParam2 |
| Shadeless / shadeless | 2369 | 574 | 2110 | `fox3DFW_ConstantSRGB_NDR` | LightMap, RoughnessMap, Normal2, Mapping, DetailBump, DepthBias, HairColor, HairRimParam1, HairRimParam2, Reflection, Shininess |
| Wrinkle_Face | 1709 | 0 | 0 | `pes3DDF_Skin_Face` | Normal2, Mapping, DetailBump |
| LightMap | 1333 | 381 | 2 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | LightMap, MaskMap |
| Basic_CNSR | 1178 | 334 | 585 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | RoughnessMap, EnvironmentMap, Normal2, Mapping, DetailBump, HairColor, HairRimParam1, HairRimParam2, Reflection, Shininess |
| Pony / pony | 1053 | 415 | 131 | `pes3DDF_Hair2` | DiffuseMap2, Normal2, Mapping, DetailBump, HairColor, HairRimParam1, HairRimParam2 |
| Boots | 797 | 364 | 62 | `pes3DDF_Boots`, blended `fox3DDC_Blin` | SpecularMap, Stain |
| Basic_CNS | 548 | 134 | 77 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | RoughnessMap, DetailMaterialMap, DetailNormalMap, Normal2, Mapping, DetailBump, HairColor, HairRimParam1, HairRimParam2, Shininess |
| Shirt_NB | 404 | 40 | 10 | `pes3DDF_Uniform` on `uni_` materials; else `fox3DDF_Blin`, blended `fox3DDC_Blin` | DetailMaterialMap, DetailNormalMap, Stain, StainMask, Badge, NumberFront, NumberBack, Name, RoughnessMap, EnvironmentMap, DepthBias, HairColor, HairRimParam1, HairRimParam2, Reflection, Shininess |
| Accessory | 317 | 0 | 0 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | RoughnessMap, Color |
| Skin_New | 271 | 70 | 110 | `pes3DDF_Skin` | - |
| Default | 240 | 0 | 0 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | - |
| Sky | 234 | 0 | 0 | `fox3DFW_ConstantSRGB_NDR` | - |
| Field_Day_G3 | 231 | 74 | 1 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | MaskMap, AmbientMap, ShadeMap, GroundColorMap, EnvParam |
| HairShaven | 198 | 190 | 8 | `pes3DDC_Hair2` | HairColor, HairRimParam1, HairRimParam2 |
| DigitalSignage | 182 | 0 | 0 | `fox3DFW_ConstantSRGB_NDR` | LedMap, LightMap, LedParam |
| Field_Night_G3 | 143 | 66 | 3 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | MaskMap, AmbientMap, ShadeMap, GroundColorMap, EnvParam |
| Sleeve | 136 | 0 | 0 | `pes3DDF_Uniform` on `uni_` materials; else `fox3DDF_Blin`, blended `fox3DDC_Blin` | DetailMaterialMap, DetailNormalMap, DepthBias |
| Uniform | 130 | 0 | 0 | `pes3DDF_Uniform` on `uni_` materials; else `fox3DDF_Blin`, blended `fox3DDC_Blin` | DetailMaterialMap, DetailNormalMap |
| Turf_Night_G3 | 128 | 0 | 0 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | DecalMap, GroundColorMap, MaskMap, TurfDetailMap, AmbientMap, ShadeMap, EnvParam |
| Simple | 93 | 93 | 0 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | - |
| LightMapReflectG3 | 90 | 60 | 0 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | LightMap, MaskMap, EnvironmentMap, EnvParam |
| Ball | 71 | 1 | 1 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | - |
| Bill | 59 | 0 | 0 | `fox3DFW_ConstantSRGB_NDR` | LedMap, AmbientMap, LedParam |
| Pants_NB | 58 | 4 | 2 | `pes3DDF_Uniform` on `uni_` materials; else `fox3DDF_Blin`, blended `fox3DDC_Blin` | DetailMaterialMap, DetailNormalMap |
| LightMapReflect | 57 | 31 | 0 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | LightMap, EnvironmentMap |
| Turf_Night | 52 | 0 | 0 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | TurfDiffuseMap, TurfFresnelMap, TurfDetailMap, TurfGrainNormalMap, TurfSlantNormalMap, DecalMap, AmbientMap, ShadeMap, EnvParam |
| Basic_CN | 51 | 2 | 6 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | Shininess, SpecularColor |
| Turf_Day | 48 | 0 | 0 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | TurfDiffuseMap, TurfFresnelMap, TurfDetailMap, TurfGrainNormalMap, TurfSlantNormalMap, DecalMap, AmbientMap, ShadeMap |
| Turf_Day_G3 | 40 | 0 | 0 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | DecalMap, GroundColorMap, MaskMap, TurfDetailMap, AmbientMap, ShadeMap, EnvParam |
| BigFlag_Night | 38 | 0 | 0 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | LightDirMap, AmbientMap, ShadeMap, Wave1, Wave2, Wave3, Wave4 |
| Basic_CNSR_LO_PlaneShadow | 36 | 8 | 4 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | LightOcclusionMap, RoughnessMap, EnvironmentMap, Reflection, Shininess |
| HairTransfer | 36 | 0 | 36 | `pes3DDF_Hair2` | DiffuseMap2 |
| BillMovie | 35 | 0 | 0 | `fox3DFW_ConstantSRGB_NDR` | LedMap, AmbientMap, LedParam |
| Field | 35 | 5 | 0 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | AmbientMap, ShadeMap, RoughnessMap, MaskMap |
| BillAnalog | 33 | 0 | 0 | `fox3DFW_ConstantSRGB_NDR` | MultiplyMap, MultiplyParam |
| 90systemAd | 32 | 0 | 0 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | Shininess, SpecularColor |
| Render2DModel | 31 | 0 | 0 | `fox3DFW_ConstantSRGB_NDR` | Add, Mul |
| Banner | 27 | 0 | 0 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | AmbientMap, ShadeMap, Shininess, SpecularColor |
| Audience | 21 | 0 | 0 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | - |
| Basic_CNS_MUV | 14 | 0 | 0 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | RoughnessMap, Shininess |
| BigFlag | 12 | 0 | 0 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | LightDirMap, AmbientMap, ShadeMap, Wave1, Wave2, Wave3, Wave4 |
| Eye | 6 | 0 | 0 | `pes3DDF_Eye` | TranslucentMap, DiffuseMap2, ViewEnvMap, EyeColor, EyeColorCenter, EyeParam |
| Skin | 5 | 0 | 0 | `pes3DDF_Skin` | - |
| Render2DModelGauge | 4 | 0 | 0 | `fox3DFW_ConstantSRGB_NDR` | Mul, Add |
| FoxDefault | 3 | 0 | 0 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | RoughnessMap |
| Game_D | 2 | 0 | 0 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | - |
| Goalnet | 2 | 2 | 2 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | - |
| Accessory_Nrm | 1 | 0 | 0 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | RoughnessMap |
| RefSphere | 1 | 0 | 0 | `fox3DDF_Blin`, blended `fox3DDC_Blin` | - |
| Wrinkle_Face_Montage | 1 | 0 | 0 | `pes3DDF_Skin_Face` | - |

## 7. What is not carried

Vertex colours, the fourth texture coordinates, mesh names and editor data, the levels of detail beyond the nearest,
cloth. PES17's wrinkle, detail and environment maps, and its specular colour and shininess numbers (6).

## 8. Proof

**Count** (`pes_old_model_check`, the exports, the compiled cgl CPK, `4cc_40_faces`, `4cc_45_uniform`,
`4cc_50_other_faces`, `4cc_35_referees`): 8420 `.model` files, all parsed; 16333 meshes drawn, 69756215 vertices,
86223695 triangles. 1506 meshes of 663 models are left out by the tool's pairing (every `.mtl` of the folder): empty
placeholder faces, sets naming other materials, and shared models whose materials lie elsewhere. 104 models were moved to
PES21's rest pose, the farthest by 49 cm (a mascot face whose whole skeleton sits lower). Bones PES21 has not:
`dsk_hair` (94 models), `dsk_belly_scall`, `dsk_belly_scal1` (13), `static` (445).

**Against another reader** (`compare_old_models.py`, the pes-model add-on): 219 export models, 699 meshes, 3893885
vertices: 0 differ.

**Tests**: `pes_old_model_test`, 11 on `.model` files built in code, also run with AddressSanitizer and UBSan; each of 14
single mutations of the reader turned one of them red.

To run:

```sh
cmake --build build --target pes_old_model_test pes_old_model_check
ctest --test-dir build -R OldModel
build/apps/pes_old_model_check --pes21 "$PES21_ROOT" EXPORTS_FOLDER 4cc_40_faces.cpk 4cc_50_other_faces.cpk
build/apps/pes_old_model_check --dump "$DUMP_AS_MADE" EXPORTS_FOLDER
tools/dev/compare_old_models.py ADDON/ModelFile.py "$DUMP_AS_MADE"
```
