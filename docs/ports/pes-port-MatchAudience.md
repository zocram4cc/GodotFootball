# PES's crowd in the match

`godot/match/pes_match.tscn` seats PES's spectators on the stadium's own rows. Code: `src/pes/audience.*` (the area file and
who sits where), `src/gdext/pes_audience.*` (meshes, motions, MultiMeshes), `godot/shaders/pes_audience.gdshader`.

## `audiarea.bin` (re-verified on st029, walks with no byte left over)

u32 x2 (0, 0 on st029), then 12 u32 block offsets, one per (side, tier): slot / 3 is the side (0 +z, 1 -z, 2 -x, 3 +x).
A block: u16 id, u16 n, n u32 sub-block offsets (absolute). A sub-block: 6 f32 bounds, u32 records, the records (96 bytes):

| off | type | meaning |
|---|---|---|
| 0 | u32 | tag (not read by the builder) |
| 4 | f32 | rows / 10 (`0x141ad0630`, byte = value x 10) |
| 8 | f32 x2 | support value of the quad, one per layout: ≥0.6 home, ≤0.4 away; +2 marks a standing quad |
| 16 | vec3 x4 | corners A front, B back, C back, D front |
| 64 | vec2 x4 | the corners on the stadium's map (choreography; not used) |

## Seats (`cobra::rd::AudienceArea`, `0x141ad2180`, `0x141ad1a90`; `Audience`, `0x141a3a640`)

Row i of n starts at D + i(C−D)/n and ends at A + i(B−A)/n; floor(length / 0.55 m) men (`xmm9` at `0x141a3b61e`), the first half a
seat in. A standing quad has 1.2 n rows, staggered, each man up to 0.45 of a row back. The crowd's vertex shader draws a man 0.1 m
below his seat. Every man faces square to his quad's front edge (D to A), so the corner stands turn towards the pitch: the
quaternions of all 45,506 records of 29nr agree within 0.02 degrees.

Who he is: below. Every seat is taken.

## A man's record (`0x141a3e430`, 48 bytes; `t0` of the crowd's vertex shader)

One array of 45,506 in memory (st029), one a seat, in the order PES builds them.

| off | value | read by the body shaders as |
|---|---|---|
| 0, 16 | place (his seat) and w; quaternion | place (drawn 0.1 m below), facing; w is not read |
| 32 | pose model 1..100 | bone buffer |
| 33 | 0; 1, 2 home colours; 3, 4 away colours | where the mask names part 0: palette row 15, column n - 1 |
| 34 | 0..63 | cell of the clothes mask: x = n & 7, y = n >> 3 |
| 35 | 0..39 | cell of the face atlas (5 a row); au_Low: the column of the skin and hair rows 7, 8 |
| 36 | bits 0-1: team shirt 0, 1, 2; bit 2: away side; bit 3: a coin; bit 6: the same as w, in 69 of 100 | shirt and composite cell (bits 0-2) |
| 37 | body 1..14 (`audi_model.fpk`'s order) | cloth cell of the normal sheet; au_Low: block of mask cells |
| 38 | 0..127 | column of the clothes palette |
| 39 | 0..2 | not read |
| 40, 44 | two RGBA8 colours from the stadium's map (the choreography's) | not read |

The draws, from PES's xorshift (`x ^= x << 13; x ^= x >> 7; x ^= x << 5`), a man: skin group (`% 100 < 51` is the side's own, here
the first; else `& 3`); face (`& 7`, skipping column 4; women `% 10` in cells 30..39; bodies 4 and 10 one more draw, column 4
or 9; a woman is every third dry body and the second rain body); supporter (`% 100 < share`), and for one a team shirt
(`< 50`, the second in 11 of 100) or clothes in team colours (the second in 11 of 100); column `& 127`; clothes `& 63`; byte 36 bit 3; byte
39 `% 3`; w (`% 100 > 30`). share = (e^4p − 1)/(e^4 − 1) x 0.8 in whole percent, p = 2.5 x (value − 0.6) home, 2.5 x (0.4 − value) away.

Proven on the captured match 29nr: from the generator state 1841551205 these draws give bytes 33-36, 38, 39 and w of all
45,506 records in order (given each man's body, side and whether he supports; up to a few other draws lie between two men), and
every quad's supporters are exactly those whose draw is below the share above.

Bodies: 0-5 summer, 6-11 winter, 12 and 13 the rain's (in dry captures only 0-5, in rain 0, 2, 3, 4, 12, 13). PES draws a body
for each of its 100 pose models (`0x141a40520`) and shares the men among them; here each man draws his own, evenly among six,
and in rain the two rain bodies take 22 of 100 (20.1 to 23.6 in four captures). Against 29nr's records our draws differ by at
most 0.2 points in any clothes cell or column, 1 point in a face, 4.5 in a body (PES's own split between the two rain bodies
is one match's 8 and 15).

## Look (`Crowd_InstancingModelDeferred_High` / `_Low`, `PesShaders_dx11.fsop`)

Face atlas `au_h_face_bsm` (5 x 8), clothes mask `au_h_mask_nomip_rgba32` (8 x 8 cells, linear sampler), palette
`au_h_col_bsm_rgba32` (128 x 16 parts x 2 shades, linear: a shade between the rows blends). A mask texel: code = max(R x 4,
G x 4 + 4, B x 4 + 8 where not zero), part = whole, shade = fraction. au_Low (PES's levels 3 to 6, all but the near stand):
mask `au_l_mask_s` / `_w` through the point sampler, 32 x 16 cells, an 8 x 8 block a body (0-5, then 12 and 13), palette
`au_l_col_bsm`. Roughness is PES's remap of `au_h_srm.g`.

A team shirt samples a whole kit texture: PES's `AudienceTextureCompositor` (`0x141a9c2f0`, `0x141a9cff0`) draws two kits a side
into 398 x 398 cells of a 1024 sheet, which the shader reads at UV x 0.777 + (shirt - 1, away) x 0.389: the worn kit, and the
file named like it with "p2" for "p1".

Row 15 of the palette is composed per match (`AudienceColorTextureCompositor`, `0x141a9c890`): column n - 1 of record byte 33 is
the first colour of a team's first kit (1, 3) or of its second (2, 4), out of `UniColor.bin` (u32 team, u8 kits, then 8 bytes a
kit: number, kind, two RGB colours); its first shade row is that colour, its second a light grey under a dark colour
(luminance below 0.5) and a dark grey under a light one. In memory the match holds those four colours as the file has them for
both teams of 29nr; whether "first and second kit" still holds when a team wears its second is inferred.

Proof by picture: with 29nr's records fed to our crowd (not kept), each man of the far stand wears PES's clothes, colours, team
colours and shirt in the same seat; saturation and brightness of the stand are within 2 % of PES's picture. With our own draws
the stand's saturation is 67.3 to PES's 68.2 (62.5 before).

Each fmdl holds the body several times; the fullest is the near mesh, the next the far one. The sheet with UV v > 1 is a
choreography card and is left out.

## Motion

`common/mob/audience_BB/motion/audi_G4_*.gani` (the same clips as in `audi_motion.bin`), baked to a texture and skinned in the vertex
shader on `au00.skl`. Proven against PES's posed bone buffers in the capture (157 instances of 16 x 3 x 4 floats, three copies
each; the pointer table of stride 0x70 lists them in model order):

- A motion's units are the bones of `skeleton/mob_high_skeletons.hkx` in its order (0 root, 1 hip, 2 dsk_hip, 3 belly, ...); unit 1
  also carries the hip's place, absolute, 1/16384 m a unit.
- A bone's model-space rotation is `unit's quaternion x (Havok reference rotation x inverse au00 bind rotation)`: the Havok pose has
  the arms out and legs straight, au00's bind has them at 45 degrees. Every joint hangs on its parent by au00's bind offset.
- The baked matrices of `sit_idle01_loop` frame 71 differ from PES's buffer by at most 0.08 degrees and 1.3 mm; 29 of the 58
  distinct poses in the capture match one clip frame within 0.5 degrees, 47 within 2 (the rest are cross-fades between clips).

How PES shares these poses (read from the capture): a person is one of 157 crowd models, and everybody of one model is
in the same pose. Groups of models: four of 25 (seated quads) and four of 14 (standing quads), picked by the quad's support value
(`0x141a3ea30`: home or away, loyal or not), then one of 3 small ones. Seated idle plays `sit_idle*` from the `idole.xml` anime set
(`animeSet/audi_animeset.bin`: 16 orders, each a graph in `transitionTable/audi_transition.bin` with loop counts and 30-60 frame
cross-fades), about half of them mirrored (left and right swapped).

## Open, with the next step for each

- Pose groups, as built now: per side 25 models on seated quads and 14 on standing ones, everybody of one model in one pose,
  odd models mirrored; each walks its order's graph (loop counts, cross-fades) from `idole.xml`, and from `get_goal_level3` /
  `lost_goal_level3` at a goal, back to `idole` at the graph's end. Inferred: models 0-24 take orders 0-11 round, 25-38 orders
  12-15; which model a person is; which half is mirrored; a delay of up to a second after the goal. Open: PES picks the group
  by the quad's support value too (`0x141a3ea30`, loyal or not) and has one of 3 small models (next: port that pick), and the
  other anime sets (chances, fouls, kick-off), which its sound events start.
- Frame rate of the motions: 60 a second is assumed. Next: read the frame counter of one instance's player across two captures.
- Goal reaction: starts on PES's own goal (`MatchFrame::sound`: a status change to 3, `PesMatch::goal_scorer`), once: the same
  change is recorded again as play goes on at the kick-off (ball on the spot, skipped), and a replay records none (on a recording
  of frames 1-4500 the events are 1423 and 4399).
- Light: the crowd now takes PES's one light (`pes_light.gdshaderinc`): colour on the encoded texels, normal from `au_h_nrm`,
  roughness, specular and translucency from `au_h_srm` as `Crowd_InstancingModelDeferred_High` writes them, preset
  `MatParamIndex_0` = 10 of the fmdl. The upper half's normals come from a cell per body.
  Open: no occlusion, and the roof's shadow is Godot's.
- Layout: the area file has two support columns; the captured exhibition match used column 0 (no away section), as here.
- Bodies: the men's share among PES's 100 pose models (why the rain bodies get more men than their models' number), and the
  winter's redraws and rain bodies. Next: read the quota loop of `0x141a3a640` and `0x141a40520` for winter.
- Shirt sheet: the compositor's other draws, right of the kit cells (numbers, shorts; no body shader reads them).
- Byte 36 bit 3, byte 39 and the colours at 40 / 44 are for other draws (`Crowd_InstancingModelDeferred_Color`, cards, flags):
  not ported.
- Not ported: chairs, stand flags, choreography cards, PES's random seed.

## Cost (RX 6900 XT, 1920x1080, 45,506 people, lit, in pose groups)

In play at stadium 54, 27-12-26: 0.2 ms of 2.3. Before, 3.0 of 5.3: a block of rows was one part to the card, there a whole side of the stadium, so 9,675 people were handed over
in six levels of detail each (30 million triangles) for the 633 in the picture. Now a part is a square of 12 m, for the full bodies of 24 m.
