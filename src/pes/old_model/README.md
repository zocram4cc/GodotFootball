# Models of PES 14 to 17

Reads the `.model` and `.mtl` files of the older games, so that their players and stadiums load in the same match as the newer formats.
`model_file.*` is the file as stored ([the layout](../../../docs/re/pes-old-model.md)), `old_model.*` what is made of it, `mtl.*` the materials and what
each PES17 shader becomes. Layout knowledge from 4cc-studio's `pes_model` crate and the `pes-model` Blender add-on; no code was copied.
