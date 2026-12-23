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

## Look (`Crowd_InstancingModelDeferred_High`, `PesShaders_dx11.fsop`)

Face atlas `au_h_face_bsm` (5 x 8), clothes mask `au_h_mask_nomip_rgba32` (8 x 8 cells; R/G/B name palette rows 0–3/4–7/8–11 and the
shade), palette `au_h_col_bsm_rgba32` (128 x 16 parts x 2 shades). Row 15 is the two teams' colours: PES composes it per match, here
it comes from the match's kit colours. Roughness is PES's remap of `au_h_srm.g`.

Each fmdl holds the body several times; the fullest is the near mesh, the next the far one. The sheet with UV v > 1 is a
choreography card and is left out.

## Motion

`common/mob/audience_BB/motion/audi_G4_{sit_idle,stand_goal}NN_loop.gani`, baked to a texture and skinned in the vertex shader on
`au00.skl`. Unit 1 is the hip's position (x 1/20480, the factor fitted for the player motions), units 2–17 the 16 rotations in model
space. Their bone order is read off the clips (mirrored pairs, the sitting pose): inferred, not from PES's rig file.

## Not PES, or not read yet

- Layout: the builder picks the support column from a match setting (`AudienceImpl +0x1D0`, 0 in the captured exhibition match, where
  every quad of st029 leans home). Column 1 is used so there is an away section (+x stand).
- The team shirt is PES's composite of the kit (`AudienceTextureCompositor`); here the kit's first colour.
- PES's `au_Low` mesh, its impostor, its switch distances (here 30 m), its random seed, chairs, stand flags, normal maps and the
  per-model cloth flags are not ported.
- The goal reaction: PES starts it from a sound event (`mob_anime_control.xml`); here the ball crossing the goal line, 25 s long,
  for the side whose keeper is at the other end.

## Cost (RX 6900 XT, 1920x1080, 45,506 people)

GPU render time, crowd shown / hidden: broadcast camera 2.4 / 2.7 ms (within noise), goal-end view 6.1 / 2.4 ms. 60 fps held.
