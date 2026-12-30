# pes21_import: what a match takes from your PES

A match is made from two things of your own PES 2021 ([how it uses them](../../docs/architecture.md)):

- **`PES2021.exe`**: the match program is translated from it when you build (`tools/build_pes_layer.sh`) and reads its constants from it while it runs.
  `pes_image.py` reads it as the program lies in memory. The file is only read, and PES need not run.
- the **start state**: the memory of a PES that waits in its menu. The game makes it by itself on its first start (`make_state.py`).

For development only, a state can be taken out of a running PES, with the `PES2021.exe` that runs:

```bash
sudo python3 tools/pes21_import/take_state.py /path/to/state "/path/to/PES 2021/PES2021.exe"
```

`/path/to/state` must not exist yet. PES stands still for some seconds while its memory is read and then goes on.

No PES bytes are in this repository; everything made from PES is made again from your install by script.

## `.impdata`: code at 0x143D14000..0x15B952000

The program carries the whole `.impdata` section (the protector's section, which holds 2,273 relocated game functions reached through `jmp rel32` thunks in
`.trace`). Most of it is plain code. In 533 of its pages the running game holds other bytes than `PES2021.exe` ([what that means for a match](../../docs/ports/pes-port-ExeDirect-handover.md)); between full captures 31 pages differ. The Ghidra bridge's
program ends at 0x143D13FFF, so the bridge cannot decompile it (`thunk_EXT_FUN_144...`); the image can be decoded, and `../dev/translate/pdata.py` does so (a
function with no `.pdata` entry gets its extent from a linear decode; a VM entry or opaque-return body is refused by name). A slim capture drops these pages;
`full_snapshot.py` serves them from the image except `IMPDATA_VOLATILE_RVA`, the 31 pages that differ in any full capture. To make that constant again:

```bash
python3 tools/pes21_import/volatile_pages.py --image "$PES_EXE" FULL_CAPTURE_DIR [FULL_CAPTURE_DIR ...]
```
