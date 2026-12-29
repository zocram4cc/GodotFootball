# pes21_import: the memory picture of your PES

A match needs two things made from your own PES 2021 ([how a match uses them](../../docs/architecture.md)):

- the **image**: PES's program as it stands in memory while it runs. The match program is translated from it when you build
  (`tools/build_pes_layer.sh`) and reads its constants from it while it runs;
- the **start state**: the memory of a PES that has started and waits in its menu. A match starts from it. The game makes it by itself on its first start
  (`make_state.py`), so you only take the image.

The image is taken by reading `/proc/<pid>/mem`, which needs `sudo`. Nothing of PES is written, and neither of the two belongs in the repository.

## Taking the image

1. Start PES 2021 (the `PES2021.exe` process) and go to its main menu.
2. The image:

   ```bash
   sudo python3 tools/pes21_import/dump_image.py /path/to/pes_full.bin
   ```

   It does not pause the game. It writes a flat dump (file offset = address − 0x140000000) and a `.maps` file beside it, and refuses to overwrite an existing
   dump without `--force`. `--pid PID` picks a process if there are several.
3. For development only: a start state out of the running PES, in place of the one the game makes, with the image of the same PES:

   ```bash
   sudo python3 tools/pes21_import/take_state.py /path/to/state /path/to/pes_full.bin
   ```

   `/path/to/state` must not exist yet. PES stands still for some seconds while its memory is read and then goes on.
4. Point the build and the game at the image: `export PES_EXE=/path/to/pes_full.bin`. The build also needs `GF_DIFF_PYTHON`, a Python with `capstone`
   ([the project's README](../../README.md)).

## Checking the image

`python3 tools/pes21_import/verify_image.py --image "$PES_EXE"` hashes every stable section against `image_hashes.json` (SHA-256 hashes only, no PES bytes)
and names any section that differs. The `diff_image_verify` test runs it whenever `PES_EXE` is set.

## Why this is allowed

The project reads your own running copy for interoperability: the format of the dump is the project's, and the hashes pin the image the translator's facts
were taken from. No PES bytes are in this repository; everything derived from PES is made again from your install by script.

## `.impdata`: code at 0x143D14000..0x15B952000 is in the image

The dump carries the whole `.impdata` section (the protector's section, which holds 2,273 relocated game functions reached through `jmp rel32` thunks in
`.trace`). It is plain code, byte-identical in `PES2021.exe`, the dump and every full capture except a few state words (31 pages in all). The Ghidra bridge's
program ends at 0x143D13FFF, so the bridge cannot decompile it (`thunk_EXT_FUN_144...`); the image can be decoded, and `../dev/translate/pdata.py` does so (a
function with no `.pdata` entry gets its extent from a linear decode; a VM entry or opaque-return body is refused by name). A slim capture drops these pages;
`full_snapshot.py` serves them from the image except `IMPDATA_VOLATILE_RVA`, the 31 pages that differ in any full capture. After a new dump or a new build of
the game, make that constant again:

```bash
python3 tools/pes21_import/volatile_pages.py --image "$PES_EXE" FULL_CAPTURE_DIR [FULL_CAPTURE_DIR ...]
```
