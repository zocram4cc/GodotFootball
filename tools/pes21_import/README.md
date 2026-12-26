# pes21_import: the memory of your PES

A match needs PES's program and its **start state** ([how a match uses them](../../docs/architecture.md)):

- the program is your install's `PES2021.exe`. The build translates the match from it (`tools/build_pes_layer.sh`), and the match program reads its constants
  from it while it runs (`apps/pes_match_program.hpp`);
- the start state is the whole memory of PES waiting in its main menu. A match starts from it, and it is taken from your own running PES.

The development tools that compare against the running game also use an **image**: PES's program as it stands in memory while it runs. A match needs none.

Both pictures are taken by reading `/proc/<pid>/mem`, which needs `sudo`. Nothing of PES is written, and neither picture belongs in the repository.

## The start state

Start PES 2021 (the `PES2021.exe` process), go to its main menu, and:

```bash
sudo python3 tools/pes21_import/take_state.py /path/to/state /path/to/PES2021/PES2021.exe
```

`/path/to/state` must not exist yet. PES stands still for some seconds while its memory is read and then goes on. Pages that are the same as the file's are not
copied into the state. `--pid PID` picks a process if there are several.

A state taken before the program was read from `PES2021.exe` leaves out what was the same as the memory dump of that time, the game's variables among it; the
match program refuses it. With that dump at hand it is made into a new one, without the running game:

```bash
python3 tools/pes21_import/convert_state.py /path/to/old_state /path/to/pes_full.bin /path/to/PES2021/PES2021.exe /path/to/state
```

## The image, for development

```bash
sudo python3 tools/pes21_import/dump_image.py /path/to/pes_full.bin
export PES_EXE=/path/to/pes_full.bin
```

It does not pause the game. It writes a flat dump (file offset = address − 0x140000000) and a `.maps` file beside it, and refuses to overwrite an existing dump
without `--force`.

`python3 tools/pes21_import/verify_image.py --image "$PES_EXE"` hashes every stable section against `image_hashes.json` (SHA-256 hashes only, no PES bytes)
and names any section that differs. The `diff_image_verify` test runs it whenever `PES_EXE` is set.

## Why this is allowed

The project reads your own copy for interoperability: the format of the dump is the project's, and the hashes pin the program the translator's facts were taken
from. No PES bytes are in this repository; everything derived from PES is made again from your install by script.

## What differs between `PES2021.exe` and the image

Laid out section by section, the file and the image differ only here:

- the two import tables (`.rdata` from 0x14252F000, 4,496 bytes; `.tls$` from 0x15B960000, 5,057 bytes): the file holds the imports' names, the running game
  the addresses Windows gave. The match program writes its own addresses there;
- the game's variables (`.data`);
- 2,941 bytes of `.impdata` (from 0x143D15F71, 533 pages) that the protection writes while the game loads, the same in every capture: small words behind
  functions' ends and in a few places of its own code;
- one byte each of `.rsrc` and `.sbss`.

## `.impdata`: code at 0x143D14000..0x15B952000

`.impdata` is the protector's section, which holds 2,273 relocated game functions reached through `jmp rel32` thunks in `.trace`. It is plain code. The Ghidra
bridge's program ends at 0x143D13FFF, so the bridge cannot decompile it (`thunk_EXT_FUN_144...`); the image can be decoded, and `../dev/translate/pdata.py`
does so (a function with no `.pdata` entry gets its extent from a linear decode; a VM entry or opaque-return body is refused by name). A slim capture drops
these pages; `full_snapshot.py` serves them from the image except `IMPDATA_VOLATILE_RVA`, the 31 pages that differ between captures. After a new dump or a new
build of the game, make that constant again:

```bash
python3 tools/pes21_import/volatile_pages.py --image "$PES_EXE" FULL_CAPTURE_DIR [FULL_CAPTURE_DIR ...]
```
