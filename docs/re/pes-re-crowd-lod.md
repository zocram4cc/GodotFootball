# PES 2021: the crowd's distance levels (25.12.2026)

Read from the image (decompiled) and from the memory of a live match capture. Partial: the pixel scale is OPEN.

## Impostors

`fox::gr` has `PluginCrowdImpostor` and the draw `DrawImpostors` (`0x1417DED30`). The draw runs only when the crowd system's word `+0x3EC` is not 1
(crowd system: the pointer at `0x143766238`). In the captured matches and in the menu it is 1: **no impostors are drawn**.

## Levels by size on screen

Per man (per block where all of it has one level), `0x14176E880` (from `0x14176D8A0`, `CrowdInstanceUpdateJob` `0x1417C2E60`):

    size  = |system+0x410 - system+0x400|        box (-1,-1,-1)..(1,1,1): 3.464
    s     = size * view+0xB0 / depth             depth along the view
    t     = s < far ? (s - far) / (near - far) : (none, level 0)
    level = clamp(int(5 t^2 + 1), 0, 6)          (s >= far: 0); xmm11 = 1.0 at `0x14176EC06`, the conversion truncates

`far` = system `+0x3F8` = 200, `near` = `+0x3FC` = 30 in a match (100 and 40 in one capture of the walk-in and in the menu); set by
`0x14176A690`, a script binding over `CrowdRenderingSettings`. So in the broadcast view (vertical 24.3 degrees) level 1 begins 29 m deep,
2 at 47, 3 at 62, 4 at 85, 5 at 120, 6 at 193.

`view+0xB0` (`0x141682420`): height `0x14373E954` (1280 in the captures: the picture's width) x projection `+0xF8` (2.61 = P00, the
horizontal scale) x 0.5 x view `+0x5CC` x camera `+0x128` x view `+0x5D4`, the last three 1.0. So s = 3.464 x 640 x P00 / depth: the box's
size in pixels of a picture 1280 wide. The worker (`0x14176B1A0`) forces levels above 2 to 6 when system `+0x3F4` is set (not in the captures).

## What a level draws

Buckets (`0x14176D8A0`): levels 0 to 2 have six each (the six cloth variants), levels 3 to 6 one each. Levels 0 to 2 are the three meshes of
`audi_model.fpk`'s bodies (about 1600, 850, 800 triangles), levels 3 to 6 the four of `au_Low.fmdl` in `audiLow_model.fpk` (416, 137, 85, 62).
Inferred from the counts and the bucket layout; the draw itself is not traced. One low body for all models.

`Crowd_InstancingModelDeferred_Low` differs from High in the cloth and colour: mask `au_l_mask_s` or `_w` (32 x 16 cells, an 8 x 8 block
a body: bodies 0 to 5 in order, then the two rain bodies; a man's clothes cell lies inside his body's block), no face atlas (rows 7
and 8 of `au_l_col_bsm` are skin and hair, their column the man's face, record byte `+0x23`), `au_l_nrm` and `au_l_srm` at the plain
UV, the team shirt where the mask's alpha is set. `au_l_mask_ns` / `_nw` (national
teams, by name) are not read.
