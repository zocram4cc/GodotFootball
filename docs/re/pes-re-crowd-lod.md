# PES 2021: the crowd's distance levels (25.12.2026)

Read from the image (decompiled) and from the memory of a live match capture. Partial: the pixel scale is OPEN.

## Impostors

`fox::gr` has `PluginCrowdImpostor` and the draw `DrawImpostors` (`0x1417DED30`). The draw runs only when the crowd system's word `+0x3EC` is not 1
(crowd system: the pointer at `0x143766238`). In the captured matches and in the menu it is 1: **no impostors are drawn**.

## Levels by size on screen

Per block of spectators, `0x14176E880` (from `0x14176D8A0`, `CrowdInstanceUpdateJob` `0x1417C2E60`):

    size  = |system+0x410 - system+0x400|        box (-1,-1,-1)..(1,1,1): 3.464
    s     = size * view+0xB0 / depth             depth along the view, at least 1e-10
    t     = s < far ? (s - far) / (near - far) : (none, level 0)
    level = clamp(round((n + 5) * t^2), 0, n + 5)     n = 1 when system+0x3EC == 0, else 0

`far` = system `+0x3F8` = 200, `near` = `+0x3FC` = 30 (40 in the menu); set by `0x14176A690`. With n = 0: level 1 from s = 146 down, 2 from 107,
3 from 80, 4 from 58, 5 from 39. The worker (`0x14176B1A0`) forces levels above 2 to 6 when system `+0x3F4` is set (not set in the captures).

`view+0xB0` is the scale from metres at 1 m to the units of s. s in pixels of the picture fits the thresholds; its writer is not found. **OPEN.**

## What a level draws

Buckets (`0x14176D8A0`): levels 0 to 2 have six each (the six cloth variants), levels 3 to 6 have one each. Most a level takes, from system `+0x08`:
850, 1200, 1500, 10000, 15000, 25000, 100000.

Inferred from that and the files, not traced to the draw: levels 0 to 2 are the three meshes of `audi_model.fpk`'s bodies (about 1600, 850, 800
triangles), levels 3 to 6 the four meshes of `audiLow_model.fpk` (`au_Low.fmdl`, about 420, 140, 85, 60 triangles; technique
`pes3DDF_Instancing_Crowd_Low`, whose shader is not read).

## Next

1. The writer of `view+0xB0` (the view packet of `CrowdInstanceUpdateParameters`, vtable `0x142A23D90`, made at `0x141769C68`), or count instances per
   level in a RenderDoc frame of PES.
2. The Low technique's shaders in `PesShaders_dx11.fsop`.
3. Then draw: levels by s, the Low bodies from level 3 on.
