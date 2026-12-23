# pes21_import: the PES 2021 image

The image is a read-only dump of the running game's memory
(`tools/pes21_import/dump_image.py`), not a decryption of the file on disk. It
is what PES's match is translated from at build time (`tools/build_pes_layer.sh`)
and what both matches map at run time.

## Making the image

1. Start PES 2021 (the `PES2021.exe` process) and reach the main menu.
2. Dump it (needs read access to the game's memory):
   `sudo -n python3 tools/pes21_import/dump_image.py /path/to/pes_full.bin`
   This reads `/proc/<pid>/mem` read-only, never writes to the game, and
   writes the flat dump (file offset = VA − 0x140000000) plus a `.maps` file.
   It refuses to overwrite an existing dump without `--force`.
3. Point the build at it: `export PES_EXE=/path/to/pes_full.bin`
   (with `GF_DIFF_PYTHON` set, as `tools/dev/diffharness/README.md` says).

## A match needs the image

PES's own match (`pes_match`) needs it: `docs/architecture.md`.

`PES_EXE` is also a required input of every match of the older GameplayFootball simulation, not only of the translation tests. The Trap action's kind-0 chain
(`0x14079A470`, run from `ElizaController::_ReactionCommands`) is translated code that reads the game's code, `.rdata`, `.data`
and the data around them as the running game holds them: `PES2021.exe` on disk is packed and its sections differ from the running
game's in thousands of 8-byte words, so the install's file cannot stand in. `Match` maps the dump copy-on-write per match
(`PesTrapMemory`) and refuses a setup without it: `gfsim_run` exits with "PES_EXE ... is not set", the gdext library fails to
load, and the `Match` tests skip. Without a dump, make one with `dump_image.py` above, then run:

```bash
export PES_EXE=/path/to/pes_full.bin PES21_ROOT=/path/to/PES2021
build/apps/gfsim_run --db-sql assets/fixtures/teams.sql --home 1 --away 2 --pes21-root "$PES21_ROOT"
```

## Checking the image

`python3 tools/pes21_import/verify_image.py --image $PES_EXE` hashes every
stable section against `tools/pes21_import/image_hashes.json` (SHA-256 hashes
only, no PES bytes) and names any section that differs. The `diff_image_verify`
ctest runs it whenever `PES_EXE` is set, and the gate fails on a mismatch.

## Interoperability basis

GF reads the user's own running copy for interoperability: the format of the
dump (flat, offset = VA − 0x140000000) is GF's, and the hashes pin the image
the pilot specs were authored against. No PES bytes ship in this repo;
everything PES-derived regenerates from the user's install by script.

## `.impdata`: code at 0x143D14000..0x15B952000 is in the image

The dump carries the whole `.impdata` section (the protector's section, which holds 2,273 relocated game functions
reached through `jmp rel32` thunks in `.trace`). It is plain code, byte-identical in `PES2021.exe`, the dump and every
full capture except a few state words (31 pages in all). The Ghidra bridge's program ends at 0x143D13FFF, so the
bridge cannot decompile it (`thunk_EXT_FUN_144...`); the image can be decoded, and `closure.py` does so (a function
with no `.pdata` entry gets its extent from a linear decode; a VM entry or opaque-return body is refused by name).
A slim capture drops these pages; `full_snapshot.py` serves them from the image except `IMPDATA_VOLATILE_RVA`, the
31 pages that differ in any full capture. After a new dump or build, regenerate that constant:
`python3 tools/pes21_import/volatile_pages.py --image $PES_EXE FULL_CAPTURE_DIR [FULL_CAPTURE_DIR ...]`.
