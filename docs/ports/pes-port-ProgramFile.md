# The program from PES2021.exe, without a memory dump of it

A match read PES's program from a dump of the running game (`PES_EXE`, 463 MB). It now reads the user's own `PES2021.exe`, and the build translates from it
too: a user needs his installed game and the start state ([pes-port-StartWithoutState.md](pes-port-StartWithoutState.md)).

## The loader: `apps/pes_match_program.hpp`

| function | does |
|---|---|
| `OpenProgram(path, why)` | takes the file; refuses, in words, one that is missing, no program, another version (time stamp and size in its header) or a dump |
| `MapProgram(va, bytes)` | backs a range with the program's bytes at those addresses, private and writable; false when the range is taken |
| `ProgramBytes()` | the size of the whole program from 0x140000000 |
| `BindImports()` | writes addresses of our own into both import tables and returns every address that stands for an import, with its name |

The file aligns its sections to 0x200 and memory to 0x1000, so they cannot be mapped as they are. The ranges are anonymous memory, and `userfaultfd` has each
64 KiB piece copied in from the file when something first touches it: no start copies 460 MB, and only the pieces touched cost memory. A kernel or sandbox
without `userfaultfd` copies the ranges whole (0.06 s warm, 0.3 s from disk, 460 MB more memory). A system call handed an untouched page fails with
`EFAULT`; PES's strings are read by this program before the system sees them.

The kernel flag used is `UFFD_USER_MODE_ONLY`, which needs no privilege (Linux 5.11 and newer).

## The imports

Windows fills two tables with the addresses of its DLLs' functions: the linker's at the start of `.rdata` (0x14252F000) and the header's at 0x15B960000. In
the file each slot holds its import's name. `BindImports` writes `0x7100000000 + 16 * n` into each slot; nothing is mapped there, and a call to one is answered by
the model of that name (`apps/pes_match_crt.cpp`, `kRuntime`). Before, the models were keyed by the addresses one Windows session had given out, read from the
image. A captured state brings its own tables with its session's addresses, and variables that hold copies of them; `BindImports` keeps those addresses naming
the same imports.

The translator used to write the header table's addresses into the C++ as constants (2,347 functions, all in `.impdata`). Both tables are now read from
memory (`xlate.py`, `Image.writable`), so **a layer built before this change does not work with this program** (it stops with `untranslated`, at a Windows
address).

## Status, 26.12. 08:30: work in progress, not to be merged

A layer translated from `PES2021.exe` alone does **not** play a match: in frame 120 it stops at `untranslated (0x1441350d7)`, called from 0x144132308, whose
code the protection rewrites while the game loads (at 0x14413230B the file has `push r14; not r14; and [rsp], r14; pop r14`, the running game
`mov r8d, 0x3EFCA82B; xor r14d, r14d`).

Proven:
- `pes_match_program_test` (4 tests) and the translator tests `test_build_layer_image`, `test_layer_list`, `test_image_identity`, `test_segment_move`,
  `test_build_layer_units`, `test_grow_layer`;
- all 75,702 listed functions translate from the file and the library compiles (four addresses of the list hold no code in the file and left it);
- `convert_state.py` turned the menu state into one without dump pages, and `pes_match` loaded it with `PES2021.exe` up to frame 120.

Not proven: a whole match, equal frames, start times, the whole suite, the Godot scene, `take_state.py` against a running PES.

## The layer

`tools/build_pes_layer.sh --exe PES2021.exe` lays the file out in `DIR/PES2021.laid` and translates that. `layer_addresses.txt` names the file by its
SHA-256. 0x1446D4B35, 0x14EB21DFC, 0x15B043C13 and 0x15B8C6059 left the list.

## The bytes that differ

Laid out as Windows lays it, the file and the dump differ in the import tables (4,496 and 5,057 bytes), in `.data`, in one byte each of `.rsrc` and `.sbss`,
and in 2,941 bytes of `.impdata` (533 pages, from 0x143D15F71). The protection writes the last while the game runs; some are code (above), some are constants
the translator bakes (0x1449BBCB0, 0x1442B6534, 0x15B5574C9).

A state taken in the main menu holds only part of them: the file with the menu state's `.impdata` pages laid over it still differs from the dump in 377 bytes
(104 pages), and translating that gives other constants than translating the dump.

## Open

- Where the layer build gets the bytes the protection writes, without running or redoing protection code. Until that is settled a build needs the dump: the
  translator still has to read the linker's import table of a dump as live memory (`Image._import_tables` ends it at the first Windows address there, so a
  layer built from a dump bakes those addresses and does not run with this program).
- The start state is still needed; PES's own start is separate work.
