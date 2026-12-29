# From PES2021.exe alone: why the memory picture is still needed

Question (29-12-26): can the match be built and started from `PES2021.exe`, so that nobody has to start PES to take a picture of its memory
(`tools/pes21_import/dump_image.py`)? **Not today.** The match crashes as it begins.

Most of the program lies openly in the exe. What the match needs and does not find there lies in the section `.impdata`, which belongs to the copy
protection: the running game holds other bytes there than the file, so it writes them as it runs. Some are instructions and constants the match
uses. Getting them out of the file would mean unpacking the protection, which this project does not do.

The attempt is on the branch `ExeDirect-wip`. There the sections are laid out from the file as they lie in memory (`src/pes/exe.hpp`,
`tools/pes21_import/pes_image.py`), and `pes_match`, the build and `make_state.py` accept the exe.

## What was measured

"Library" is the translated code `pes_match` is built with. "Start state" is what `make_state.py` leaves behind: PES waiting in its menu.
"Picture" is the dump of the running game. All matches: teams 701 and 702, seed 3, with the owner's exe.

| library from | start state from | match |
|---|---|---|
| picture | picture | the reference, 65,546 frames |
| exe | picture | crashes in frame 1235 |
| picture | exe | crashes in frame 1235 |
| picture | exe, its 2,941 differing bytes of `.impdata` taken from the picture | runs to the end; only the three officials' numbers differ |

The officials' numbers also differ between two start states made from the same picture, so those are no fault of the exe.

With the start state from the picture, a match also crashes if only the 12 functions or only the 38 constants below are the picture's.

## Where the exe and the picture differ

| where | what | from the exe |
|---|---|---|
| `.data`, the program's variables | the running game's values | does not matter: `make_state.py` always took them from the exe |
| import slots at `0x14252F000` and in `.tls$` | Windows' addresses of its functions; the exe holds their names | mended on the branch: each function is given an address |
| one byte each at `0x15B957010` and `0x15B95F000` | flags the running game sets | does not matter: the match ran with the exe's |
| `.impdata`, 2,941 bytes | written as the game runs | **crash** |
| 756 bytes between sections, 373 of them behind the code at `0x14252E800` | written as the game runs | does not matter: the match ran without them |

Two further things the exe needs, both on `ExeDirect-wip`:

- The exe's header names only the protection's import table (slots in `.tls$`). PES's own table stands in `.rdata` at `0x143394CD8` and has to be
  read too.
- Windows holds some functions as one (seen under Wine: `atoi` and `atol`, both `memcpy`, a few of the C++ library). With addresses made up by us
  they have to be made one again.

## The functions that differ

A library translated from the exe differs from the picture's in 50 of 75,886 functions.

- **38 read a constant the running game has rewritten**, at seven places: `0x1449BBCB0` (28 functions), `0x1442B6534`, `0x14EC029BB`,
  `0x15B5574C9`, `0x14EB21DFC`, `0x14406C150`, `0x15B6E4BC3`.
- **12 have other instructions:** `0x143F0826D`, `0x144132308`, `0x143FE1E94`, `0x14415B6EE`, `0x14445F7EC`, `0x14EA7B09D`, `0x15AB9A0F0`,
  `0x15AEAF114`, `0x15B123375`, `0x15B17879C`, `0x15B42757C`, and `0x14252E758`, which runs on past the end of the code section into bytes the
  exe lacks. Breakpoints showed that a match runs the first two, and PES's start none of the twelve. Which of the 38 run was not looked at.

Two more entries of the address list, `0x14EB21DFC` and `0x15B8C6059`, are data the running game fills in. The translator cannot make functions
of the exe's bytes there; the branch takes them out of the list.

## An exe without the 4chan Cup's changes

No original exe from Steam was at hand. The oldest backup, `PES2021.exe.bak` of 2020, differs from the owner's in 342 bytes in 11 places, and in
its header.

- Every listed function translates from it. Nine differ from the cup's: `0x1415AB7BC`, `0x141EC3A20`, `0x141EC3F21`, `0x141EC4560`,
  `0x141F51630`, `0x14252E690`, `0x14252E6F0`, `0x14252E700`, `0x14252E758`.
- Today the build would refuse its picture, because the picture's hash differs from the address list's (`layer_list.py`, `check_image`). The
  message now names the sections that differ and says that the cup's changes are expected.
- The library holds copies of the tables its functions read. A library built from the cup's exe would not show another exe's tables, so each
  exe needs its own build.
- To support such an exe: take its picture, let the check accept its hash too, and prove a match with it. None of this was tried.
