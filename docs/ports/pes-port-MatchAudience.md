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
below his seat. A side faces the pitch as one (`0x141ad09e6`), corner quads too.

Who he is (`0x141a3e430`): share = (e^4p − 1)/(e^4 − 1) x 0.8, p = 2.5 x (value − 0.6) for home, 2.5 x (0.4 − value) for away.
A supporter wears the shirt (half) or clothes in the team's colours.

Seats, people and colours are read from the code and the shader, not compared with PES's per-instance buffer (no copy of it was
found in the capture): inferred, where the motions below are proven. Next: hook the job that fills it (`CrowdInstanceUpdateJob`).

## Look (`Crowd_InstancingModelDeferred_High`, `PesShaders_dx11.fsop`)

Face atlas `au_h_face_bsm` (5 x 8), clothes mask `au_h_mask_nomip_rgba32` (8 x 8 cells; R/G/B name palette rows 0–3/4–7/8–11 and the
shade), palette `au_h_col_bsm_rgba32` (128 x 16 parts x 2 shades). Row 15 is the two teams' colours: PES composes it per match, here
it comes from the match's kit colours. Roughness is PES's remap of `au_h_srm.g`.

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
  `MatParamIndex_0` = 10 of the fmdl. The upper half's normals come from a cell per cloth and face variant: crowd model `m` of
  PES's 157 takes cell `(m - 1) % 6` (record byte `+0x25`, written at `0x141a3e430`'s caller from the model table at
  `AudienceImpl + 0x10`, 0x1c bytes each: `+0` variant, `+4` a factor 0.89-1.03, probably the height, not used here).
  Open: no occlusion, and the roof's shadow is Godot's.
- Far crowd: `au_Low` and PES's switch distance (ours is 30 m). Next: read `CrowdRenderingSettings`.
- Layout: the area file has two support columns; the captured exhibition match used column 0 (no away section), as here.
- The team shirt is PES's composite of the kit (`AudienceTextureCompositor`); here the kit's first colour. Next: port the composite.
- Not ported: chairs, stand flags, choreography cards, PES's random seed, the per-model cloth flags.

## Cost (RX 6900 XT, 1920x1080, 45,506 people, lit, in pose groups)

GPU render time, crowd shown / hidden: broadcast camera 7.6 / 5.5 ms, goal-end view 10.6 / 4.2 ms. 60 fps held.
