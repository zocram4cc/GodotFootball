# How PES 2017 puts a man together

Sources: a PES 2017 install (its `Data/` archives and the 4cc `download/` archives), the 4cc export of
/cgl/, the AET compiler that builds 4cc CPKs, and 4cc-studio (read as documentation). The program
`PES2017.exe` is packed: its code cannot be read from the file, only its plain strings. So the files are
the evidence, and every rule says how sure it is: **CONFIRMED** (read in the files), **INF** (follows
from the files, not seen running), **OPEN**.

## The install

- CONFIRMED. `Data/*.cpk`, then `download/*.cpk` in `DpFileList.bin` order, later ones winning, and
  `.cpk` files inside a `.cpk` (PES packs faces and player symbols that way). This is what `pes::PesVfs`
  already does for PES 2021.
- CONFIRMED. The version is the program's name: `PES2017.exe` (2014, 2015, 2016 alike).
- CONFIRMED. Stock files are often WESYS-packed (`\x?? 0x10 ?? "WESYS"`, zlib from byte 16), mod files
  often plain. Both are read.
- INF. `model/character/...` lives under `common/character0/` (stock) and `common/character1/` (updates).
  `character1` wins: only 3 names are in both, and the 4cc FPC pack counts on it (its `collar_001.model`
  sits in `character1` over the stock one in `character0`).

## The man

Five XML files list what PES draws. All paths are relative to `model/character/`; `./` is the folder of
the XML file itself.

| file | what it lists |
|---|---|
| `character_config.xml` | bare arm, thighs (middle, long, short), skin textures 0..7 |
| `uniform/uniform_config.xml` | shirt, collar, shorts, sleeves, socks, per setting |
| `face/face_config.xml` | the common eyes, mouth, neck and head |
| `hand/hand_config.xml` → `hand/hand00/hand_hand00.xml` | `handL`, `handR` |
| `glove/g%04d/glove.xml` | `gloveL`, `gloveR` |

An entry is `<model level="0" type="..." path="..." material="..."/>`: a `.model`, its `.mtl`, and the
part of the man it is. `level="1"` entries are the `d/` models; `type="shadow"` entries have no level.
Neither is drawn here (OPEN: when PES draws them).

### uniform_config.xml

| block | id | INF: meaning |
|---|---|---|
| `<shirt id>` | 0..3 | tight × 2 + untucked: 0 `shirt_in`, 1 `shirt_out`, 2 `shirt_in_tight`, 3 `shirt_out_tight`, each with its under-shorts (`pants_in_sub` / `pants_out_sub`) |
| `<short_sleeve id>` | 0..3 | tight × 2 + captain. OPEN: when PES takes this list over the numbered sleeve below |
| `<glove_sleeve>` | | the sleeve under goalkeeper gloves |
| `<socks id>` | 0..3 | the player's sock setting: middle, long, short, no guard |
| `<skin id>`, `<specular id>` | 0..7 | skin colour |

The numbered parts come from the kit's settings, with the names the program builds (CONFIRMED in its
strings): `nocloth/pants_%03d.model`, `nocloth/collar_%03d.model`, and
`nocloth/sleeve_<short|long|half|inner>_[cap_][tight_]%03d.model` (`sleeve_glove[_cap][_tight]` for a
long sleeve under gloves). INF: the sleeve's type and number are chosen as PES 2021 chooses them
(`pes-kit-assembly.md`); its kit settings are the same record.

### What a part without an entry means

An entry that is not there draws nothing. The 4cc "full player customisation" pack (`4cc_04_fpc.cpk`)
hides the stock player that way, and by that alone (CONFIRMED by comparing its files with `Data/`):

- it removes `shirt id 0` (shirt tucked in), `socks id 2` (short socks), `thigh_short` and the glove sleeve;
- it replaces `collar_105`, `pants_016` and the long sleeves with empty models of 852 bytes;
- it adds skin 7, whose textures are transparent (and draws skin with alpha test).

So an FPC player (long sleeves, tucked, short socks, skin 7, boots and gloves that do not exist, and a
kit with collar 105 and shorts 16) has no stock body at all, and his face folder gives him one. Nothing
here needs to know about FPC.

### The kit's settings

`uniform/team/<team>/<team>_DEF_<1st..|GK1st>_realUni.bin`: the 120-byte record PES 2021 reads too
(4cc-studio decodes every version's alike). Sleeve codes, shorts model, collar, winter collar, shirt
pattern, and the five textures in `uniform/texture/`: `u0711p1` (kit), `_back` (name and number font),
`_leg`, `_chest`, `_name`.

## The face folder

`face/real/<player id>/` (in the 4cc packs itself a `.cpk`).

- CONFIRMED. `face.xml` lists models the same way; `*` in a path is `win32`.
- CONFIRMED. `type` is one of the program's names: `face_neck`, `handL`, `handR`, `gloveL`, `gloveR`,
  `uniform`, `shirt`, `pants_nocloth`, `eye`, `mouth`, `parts`, ... The AET compiler takes it from the
  start of the file's name and calls everything else `parts`.
- INF. An entry of a stock part's type stands in place of that part; `face_neck` in place of the common
  neck and head; `parts` is added.
- CONFIRMED (AET). `hair_high_win32.model` with `hair.mtl` is not listed: the program loads it by name.
  OPEN: `hair_d_win32.model`.
- CONFIRMED. `<dif>` holds, in base64, the `FACE` version 5 block PES 2021 calls `face_diff.bin`: where
  the eyes and mouth sit and how large the eyes are (0 hides them).
- CONFIRMED. `model/character/uniform/common/<team>/...` holds models and textures a whole team shares.

## Kit-dependent files

CONFIRMED (the compiled 4cc files). `u0<team>p0` in a path, in `face.xml` or a `.mtl`, stands for the
kit worn: `u0711p0` is `u0711p2` in the second kit and `u0711g1` for the keeper. PES 2021's 4cc packs
do the same.

## Boots and gloves

`boots/k%04d/boots.model` with `boots.mtl`; `glove/g%04d/glove.xml`. A number with no folder draws
nothing. The numbers are the player's setting from the EDIT save: the install's `PlayerAppearance.bin`
(60 bytes a player) holds the same default record for every 4cc player.

## In the match

`--home-looks ROOT` and `--away-looks ROOT` give one side's faces, kits, boots and gloves from the
install at `ROOT`; each side is built from its own library. The kit, the face folder, the common team
files and the textures come from that install; the skeleton, the shaders, the name glyphs, the hands'
poses and the look (`man_look`, from the team file) from PES 2021. Chosen here, not read from PES 2017:

- A man with no face folder gets his head from PES 2021's face editor; when his record names no hair PES
  2021 ships, he keeps the older install's bare stock head.
- The stock eyes are PES 2021's: an older `eye.mtl` names no sclera and no iris picture.
- Skin whose material names no picture takes the colour and specular pictures the XML files list for the
  man's skin colour.
- Kit cloth takes the older `uniform.mtl`'s normal map for its material, laid over UV1 (x in alpha, y in
  green: INF, from the textures and the models' UVs). The fabric's weave is still PES 2021's pattern,
  by the older kit's pattern number.
- A model listed with another folder's `.mtl` takes the materials that one lacks from the `.mtl` of the
  same name beside the model. The AET compiler writes such a `face.xml` for a team's shared models
  (`material="./materials.mtl"`); what PES 2017 does with it is OPEN.
- A material that tests alpha keeps what lies above its own `alpharef` (INF: the comparison is not read;
  cgl's references are all 0, and a test that kept them too would test nothing).

## Open

- What draws the `level="1"` `d/` models, the shadow models and `hair_d`.
- Whether PES 2017 adds its common eyes and mouth to a face folder's head, or only to a made face.
  PES 2021 does; this follows it.
- A PES 2016 install has the same five XML files at the same places (CONFIRMED by name; no man of it
  built yet). PES 14 and 15 have no install here: their files are read by the same rules where the names
  match.
