# Stadiums of PES 2015 to 2017

Read on PES 2017's `dt30_win.cpk` and three of 4cc's stadium packs for it (44 stadiums). PES 2016's install has the same files. PES 2015 is not on this PC.
The models and materials are those of the old players: [pes-old-model.md](pes-old-model.md). Code: `src/pes/old_stadium.*`, `src/pes/stadium_pack.*`,
`godot/shaders/pes_old_stand.gdshaderinc`.

## Files

All under `common/bg/model/bg/`. A path in a file is `./x`, beside that file, or `model/...`, from `common/bg/`.

| file | what it is |
|---|---|
| `stadium/stNNN/st_{df,dr,nf,nr}.xml` | the parts for day or night, fine or rain: `<model path material type>` |
| `stadium/stNNN/tv_*.xml`, `.mtl` | the screens; a sampler whose path is `%TV_BOX00`, `%TV_BOX01`, `%TV_LINE00` or `%TV_LINE01` shows that picture |
| `stadium/stNNN/etc/light_config_*.xml` | the sun (`Parallel`), exposure, fog |
| `stadium/stNNN/texture/*/lmNN.dds` | the light on the walls |
| `stadium/stNNN/texture/*/st_ambient.dds`, `st_shade.dds` | the light on the ground: the sky's, and (alpha) where the sun or the floodlights reach |
| `pitch/stNNN/pitch_{s,w}_*.xml` | the pitch, summer's and winter's |
| `sky/stNNN/`, `audi/area/stNNN/data/audiarea.bin` | the sky; the crowd's seats, in PES 2021's format |

`type` is `bg_<side>_<tier>` (front, back, left, right, center; lower, middle, upper), `bg_game` (in play alone) or `bg_demo` (in scenes alone).
A list may name no part: 4cc's packs empty a stadium that way. A part may be another stadium's (PES 2017's st030 is made of st001's). A set of packs may
spread a stadium over several `.cpk` files, one loaded over the other.

## Drawing

From the pixel programs in `dt15_win.cpk`, `shader_bin/spack.bin` (`ps_3_0`). Colours are linear; `mask` is `MaskMap`, `E` the material's `EnvParam`.

- `LightMapG3`: `light = (lm.rgb / lm.a)^2`, by the second texture space; `colour = diffuse (1 + mask.r (E.x - 1))`, then towards white by `mask.g E.y`.
  The mask lies over the ground: `(x / 340.8 m, z / 314.9 m) + 0.5`.
- `LightMapReflectG3`: the same, and `environment * brightness of the light * SpecularMap.r` on top.
- `Field_Day_G3`: `light = ambient^2 + shade.a^2 * sun * (n . l) / pi`; `Field_Night_G3`: `ambient^2 + 1.947 shade.a^2`. Pictures at `(x / 210 m, z / 150 m) + 0.5`.
  The colour goes to `GroundColorMap` by `mask.b`.

## In a match

- An old stadium stands in for Konami Stadium (29): its grass, goals, flags, hoardings, floodlights and sky's light are used, nothing else of it.
- The old light is in units of its own. One number brings it into this game's: the middle of the pitch is as bright by the old stadium's light as by this game's.
- The old grass lies a centimetre under this game's, lit as the ground round it: in some stadiums (st014, st027) it reaches far beyond the pitch. A pitch whose
  `.mtl` names any shader but `Turf*` is a design of the stadium's own (4cc's wood, water, purple) and takes the place of the grass.
- The exposure stays within the file's `ExposureMin` and `ExposureMax`, brought over by the same number. Without that a bright painted box makes the grass black.
- Shadows fall from the old stadium's sun. A part that stands between it and grass the old game's picture shows lit throws none (the painted boxes many of 4cc's
  stand in); at night none does, as the floodlights are not where the stadium's are.

Left out: the cards and flags in the stands (`cheer`, `bigflag`, `scarecrow`), the electronic ring (`ad_*`), glows (`effect_config`), the colour tables (`cg_*`), fog.
