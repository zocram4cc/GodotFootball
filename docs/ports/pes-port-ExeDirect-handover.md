# Building and playing from `PES2021.exe` alone

The goal (owner, 30-12-26): `PES2021.exe` as it is on disk is the only program file the build, `make_state.py`, `pes_match` and our analysis use.
No memory picture (`dump_image.py`). (C) marks what was measured, (INF) what is inferred.

## 1. Where it stands

- **A match plays from `PES2021.exe` alone (C)**: library, start state and match, with the picture hidden from the start and the match.
- **It is the picture's match (C)**: eight cases, 420,408 frames, no difference, nothing left out. Section 4b.
- What it took: two small functions of our own (`src/pes/packed_makers/pes_adapter.cpp`). No bytes of the picture are in them or anywhere in the
  repository, and nothing unpacks or runs the protection.
- It no longer stops anywhere we have tried.
- Functions the exe does not hold and no match has reached end the match with a message (`src/pes/packed_makers/not_in_the_exe.cpp`). Section 3a.
- The picture is gone from the build, the start state, the match, the game, the tests and the install guide. `PES2021.exe` is known by its hash.

## 2. How to reproduce

Variables: `REPO` (a checkout of this project), `PES_ROOT` (the PES 2021 folder), `PYENV` (a Python with `capstone` and `unicorn`),
`WORK` (a folder with a few GB free).

```bash
cd "$REPO"; git submodule update --init
export PES_EXE="$PES_ROOT/PES2021.exe" GF_DIFF_PYTHON="$PYENV/bin/python"
cmake -S . -B build -G Ninja -DPES_EXE="$PES_EXE"
cmake --build build
cmake --build build --target pes_match pes_match_emulate
python3 tools/pes21_import/make_state.py "$PES_ROOT" "$WORK/state" --program "$REPO/build/apps/pes_match_emulate"
./build/apps/pes_match_emulate "$WORK/state" "$PES_EXE" "$PES_ROOT" --home 701 --away 702 --seed 3 --level 5 --minutes 10 --night 1 \
  --season 0 --weather 0 --injuries 1 --substitutions 3 --stadium 29 --one-match > "$WORK/frames.bin"
```

Expected: `make_state.py` ends without output and leaves `$WORK/state`; the match ends 0:1 after 65,546 frames with
`pes_match: frame 66880: the match is taken down`. Teams 701 and 702 are the 4chan Cup's; with others the match is another.

To compare with the picture again, take the commit `c7ab93f31`: the last that reads both.

## 3. The functions that differ

"Named by" lists translated functions that call it directly or hold its address; most are reached through computed jumps, so the list is not complete.

| function | section | named by | differs in | runs: start / match (first frame) | what it does | state |
|---|---|---|---|---|---|---|
| `0x14252E758` | .trace | none found | instructions | start no / match no | not read | **open: never ran in any test** |
| `0x143F0826D` | .impdata | none found | instructions | start no / match ≥2 (first final frame 1235; 4 of 5 runs) | part of the packed maker `0x143EFF170`; not entered any more | done: `src/pes/packed_makers` |
| `0x143F230A0` | .impdata | none found | constant from `0x1449BBCB0` | start no / match ≥1 (first final frame 30535; 3 of 5 runs) | result masked with the constant is not used afterwards as far as read (INF) | runs from the exe; no effect found in the comparison |
| `0x143F3D5F0` | .impdata | none found | constant from `0x14EC029BB` | start no / match no | not read | **open: never ran in any test** |
| `0x143F56560` | .impdata | none found | constant from `0x1442B6534` | start no / match ≥4 (first final frame 8843; 4 of 5 runs) | chooses one of a few numbered cases from a record and the ball; the constant only changes a register that is overwritten | runs from the exe; no effect found in the comparison |
| `0x143FB5E20` | .impdata | none found | constant from `0x14EB21DFC` | start no / match ≥2 (first final frame 34439; 4 of 5 runs) | direction between two neighbouring points of a track, scaled; the constant is loaded and rbx is then restored | runs from the exe; no effect found in the comparison |
| `0x143FE1E94` | .impdata | address: `0x14415B290`, `0x15B00C820`, `0x15B099D90` +3 | instructions | start no / match no | not read | **open: never ran in any test** |
| `0x1440ECF40` | .impdata | address: `0x14420CBCB` | constant from `0x1449BBCB0` | start no / match ≥128 (first so2 frame 52744; 2 of 5 runs) | not read; compared by its effect only | runs from the exe; no effect found in the comparison |
| `0x1440F35F0` | .impdata | none found | constant from `0x1449BBCB0` | start no / match ≥128 (first so2 frame 52744; 2 of 5 runs) | not read; compared by its effect only | runs from the exe; no effect found in the comparison |
| `0x144132308` | .impdata | none found | instructions | start no / match ≥2 (first final frame 767; 4 of 5 runs) | part of the packed maker `0x14412DD20`; not entered any more | done: `src/pes/packed_makers` |
| `0x1441350D2` | .impdata | none found | constant from `0x14406C150`, `0x15B6E4BC3` | start no / match ≥2 (first final frame 767; 4 of 5 runs) | part of the packed maker `0x14412DD20`; not entered any more | done: `src/pes/packed_makers` |
| `0x14415B6EE` | .impdata | address: `0x143F28320`, `0x1440C63B0`, `0x144614910` +12 | instructions | start no / match no | not read | **open: never ran in any test** |
| `0x14416D060` | .impdata | none found | constant from `0x1442B6534` | start no / match ≥4 (first final frame 6979; 4 of 5 runs) | copies the newest fitting record of 0x64 bytes out of a ring of eight; the constant only changes a register that is overwritten | runs from the exe; no effect found in the comparison |
| `0x14417D0C0` | .impdata | none found | constant from `0x1449BBCB0` | start no / match ≥2 (first final frame 1279; 4 of 5 runs) | sorts 40 numbers at +0x1A8 into kinds at +0x248; the constant only goes into a byte at `0x15B798077` | runs from the exe; no effect found in the comparison |
| `0x1442D8390` | .impdata | none found | constant from `0x1449BBCB0` | start ≥2 / match no | not read; compared by its effect only | runs from the exe; no effect found in the comparison |
| `0x14445F7EC` | .impdata | address: `0x1448FB5A0`, `0x1448FB609`, `0x1448FB623` +6 | instructions | start no / match no | not read | **open: never ran in any test** |
| `0x1444C7C10` | .impdata | none found | constant from `0x14EC029BB` | start ≥1 / match no | not read; compared by its effect only | runs from the exe; no effect found in the comparison |
| `0x144612E20` | .impdata | none found | constant from `0x15B5574C9` | start no / match no | not read | done: `pes_match` writes over its entry |
| `0x144841ED0` | .impdata | none found | constant from `0x1449BBCB0` | start ≥1 / match no | makes a table of pointers larger; the constant is loaded and overwritten | runs from the exe; no effect found in the comparison |
| `0x1448FC840` | .impdata | none found | constant from `0x1449BBCB0` | start no / match ≥2 (first two frame 28268; 1 of 5 runs) | not read; compared by its effect only | runs from the exe; no effect found in the comparison |
| `0x1448FC8C7` | .impdata | address: `0x1448FC840`, `0x1448FC8F8`, `0x1448FC909` +7 | constant from `0x1449BBCB0` | start no / match no | not read | **open: never ran in any test** |
| `0x1448FC8F8` | .impdata | address: `0x1448FC840`, `0x1448FC8C7`, `0x1448FC909` +7 | constant from `0x1449BBCB0` | start no / match no | not read | **open: never ran in any test** |
| `0x1448FC909` | .impdata | address: `0x1448FC840`, `0x1448FC8C7`, `0x1448FC8F8` +7 | constant from `0x1449BBCB0` | start no / match no | not read | **open: never ran in any test** |
| `0x1448FC90E` | .impdata | address: `0x1448FC840`, `0x1448FC8C7`, `0x1448FC8F8` +7 | constant from `0x1449BBCB0` | start no / match no | not read | **open: never ran in any test** |
| `0x1448FC930` | .impdata | address: `0x1448FC840`, `0x1448FC8C7`, `0x1448FC8F8` +7 | constant from `0x1449BBCB0` | start no / match no | not read | **open: never ran in any test** |
| `0x1448FC9C2` | .impdata | address: `0x1448FC840`, `0x1448FC8C7`, `0x1448FC8F8` +7 | constant from `0x1449BBCB0` | start no / match no | not read | **open: never ran in any test** |
| `0x1448FC9D7` | .impdata | address: `0x1448FC840`, `0x1448FC8C7`, `0x1448FC8F8` +7 | constant from `0x1449BBCB0` | start no / match no | not read | **open: never ran in any test** |
| `0x1448FCA2E` | .impdata | address: `0x1448FC840`, `0x1448FC8C7`, `0x1448FC8F8` +7 | constant from `0x1449BBCB0` | start no / match no | not read | **open: never ran in any test** |
| `0x1448FCA4D` | .impdata | address: `0x1448FC840`, `0x1448FC8C7`, `0x1448FC8F8` +7 | constant from `0x1449BBCB0` | start no / match no | not read | **open: never ran in any test** |
| `0x1448FCA73` | .impdata | address: `0x1448FC840`, `0x1448FC8C7`, `0x1448FC8F8` +7 | constant from `0x1449BBCB0` | start no / match no | not read | **open: never ran in any test** |
| `0x144946050` | .impdata | none found | constant from `0x1449BBCB0` | start no / match ≥1 (first so1 frame 34121; 1 of 5 runs) | not read; compared by its effect only | runs from the exe; no effect found in the comparison |
| `0x144946084` | .impdata | address: `0x144946050` | constant from `0x1449BBCB0` | start no / match no | not read | **open: never ran in any test** |
| `0x144946144` | .impdata | address: `0x144946050` | constant from `0x1449BBCB0` | start no / match no | not read | **open: never ran in any test** |
| `0x144946166` | .impdata | address: `0x144946050`, `0x144946144` | constant from `0x1449BBCB0` | start no / match no | not read | **open: never ran in any test** |
| `0x144946172` | .impdata | address: `0x144946050`, `0x144946144`, `0x144946166` | constant from `0x1449BBCB0` | start no / match no | not read | **open: never ran in any test** |
| `0x144946179` | .impdata | address: `0x144946050`, `0x144946144`, `0x144946166` +1 | constant from `0x1449BBCB0` | start no / match no | not read | **open: never ran in any test** |
| `0x1449461A7` | .impdata | address: `0x144946050`, `0x144946144`, `0x144946166` +2 | constant from `0x1449BBCB0` | start no / match no | not read | **open: never ran in any test** |
| `0x1449461AE` | .impdata | address: `0x144946050`, `0x144946144`, `0x144946166` +3 | constant from `0x1449BBCB0` | start no / match no | not read | **open: never ran in any test** |
| `0x1449461E1` | .impdata | address: `0x144946050`, `0x144946144`, `0x144946166` +4 | constant from `0x1449BBCB0` | start no / match no | not read | **open: never ran in any test** |
| `0x144A61270` | .impdata | none found | constant from `0x15B5574C9` | start ≥2 / match no | empties a table of records; the constant is loaded and rbx is then restored | runs from the exe; no effect found in the comparison |
| `0x144A994A0` | .impdata | none found | constant from `0x1442B6534` | start ≥2 / match no | puts pointers in order by the 16-bit number they point at (a sort's choice of the middle); the constant is added to a register that is then restored | runs from the exe; no effect found in the comparison |
| `0x144AC9EF0` | .impdata | none found | constant from `0x1442B6534` | start no / match no | not read | **open: never ran in any test** |
| `0x144AED900` | .impdata | none found | constant from `0x1449BBCB0` | start no / match no | not read | **open: never ran in any test** |
| `0x14EA7B09D` | .impdata | address: `0x1448F2FE0`, `0x1448F302E`, `0x1448F3061` +3 | instructions | start no / match no | not read | **open: never ran in any test** |
| `0x15AB9A0F0` | .impdata | address: `0x15595BAF0` | instructions | start no / match no | not read | **open: never ran in any test** |
| `0x15AEAF114` | .impdata | address: `0x143F667C0`, `0x144903170`, `0x144903203` | instructions | start no / match no | not read | **open: never ran in any test** |
| `0x15B00C820` | .impdata | none found | constant from `0x1449BBCB0` | start no / match no | not read | **open: never ran in any test** |
| `0x15B123375` | .impdata | address: `0x144132308` | instructions | start no / match no | not read | **open: never ran in any test** |
| `0x15B17879C` | .impdata | address: `0x143F0826D` | instructions | start no / match no | not read | **open: never ran in any test** |
| `0x15B42757C` | .impdata | address: `0x143F24070`, `0x143F546F0`, `0x14402FDA0` +13 | instructions | start no / match no | not read | **open: never ran in any test** |

### 3a. Which of them matter

Each differing value was followed through the exe's own translation on every path, until it is overwritten or used.

- **38 constants:** 32 are overwritten before any use or not used at all; `0x143F3D5F0` overwrites its answer in the end. `0x14417D0C0`, `0x1442D8390`,
  `0x144AED900` and `0x15B00C820` only put the value into another word of `.impdata`. `0x1444C7C10` tests it and does not use the result (INF; it runs
  in PES's start, whose memory is equal). `0x1441350D2` uses it and is part of a maker we replaced.
- **12 changed "functions":** seven are memory cells that other code reads and writes, and are off the address list (`0x143FE1E94`, `0x14415B6EE`,
  `0x14445F7EC`, `0x14EA7B09D`, `0x15AEAF114`, `0x15B42757C`, `0x15B17879C`). `0x144132308` and `0x143F0826D` are pieces of the replaced makers.
  `0x14252E758`, `0x15AB9A0F0` and `0x15B123375` are really other code; nothing has reached them, and they stop with a message.
- **The other readers of a differing word:** in most the value is overwritten or goes into another such word. 16 load the value at `0x14ED0C930` and
  `0x15B173910` uses two others; none has ever run, and they stop with a message. `0x143F20000` and `0x1448C21A0` use one in arithmetic, run in
  matches, and change nothing there (C).

Run counts (C): each of these functions carried a counter in a library built from the picture; "≥n" is the last power of two reached. Runs: PES's own
start, a 10-minute match, a cup final with goals, two drawn matches with and without a shoot-out, and two matches in one run. 17 of the 50 run: 12 in
matches, 5 only in PES's start. Of another 183 functions that read a differing word of `.impdata`, 58 run.

## 4. The two functions of our own

Both make a small object for a caller in the open code. The protection has moved them into its section and rewritten them, and the exe does not hold
them as they run. Neither checks anything: each fills 0x28 bytes and answers with their address. So they are game code, not the protection's own.
What they write was found by filling the object with a known value before the call and looking at it afterwards.

| function | called by | gets | leaves |
|---|---|---|---|
| `0x143EFF170` | `0x1404248F0` through `0x140456070`, when a match is made (frame 1235) | rcx: a block of 0x28 bytes just taken | zero at +0, +8, +0x10 (one byte), +0x14 (four), +0x18, +0x20 (four); rax = rcx |
| `0x14412DD20` | `0x140A0C580` through `0x140A131F0`, for its member at +0x1B0 (frame 767) | rcx: the member | the class's table `0x1426407F0`, seven times 0xFF ("none", INF), a count of 0; rax = rcx |

The four bytes at `0x15B17879C` were read only inside `0x143EFF170`, so they are not needed any more.

## 4b. The proof

Each case was played twice at the same time, from the picture and from the exe alone, and compared frame by frame.

| case | frames | that differ |
|---|---|---|
| 701 v 702, seed 3, 10 minutes | 65,546 | 0, the officials' numbers left out |
| 701 v 701, seed 2, extra time and shoot-out | 63,431 | 0 |
| cup final, seed 5 | 37,350 | 0 |
| 703 v 705, seed 11 | 43,506 | 0 |
| 701 v 702, seed 12 | 47,232 | 0 |
| two matches in one run, seed 7 (cut off at 90,000) | 90,000 | 0 |
| 821 v 881, seed 21, rain, stadium 5 (`pes_match`) | 34,542 | 0 |
| 761 v 823, seed 22, snow by day in winter, stadium 12 (`pes_match`) | 38,801 | 0 |
| 701 v 702, seed 3, 10 minutes, once more (`pes_match`) | 65,546 | 0 |

**The officials.** PES picks them in its own start, before any match, and that start takes its seed from the PC's clock. So two start states have
different officials, whatever they are made from. For all cases but the first both states were made with a fixed seed, and the officials are equal too.

Since the evening of 30-12-26 the officials are drawn before every match, from its seed
([the officials' draw](../re/pes-re-officials-pick.md)): then the start state no longer decides who they are.

**The memory.** The two seeded start states hold the same heap and the same variables. After frame 62,000 of the shoot-out match the heap, the stack
and the lists of sounds are the same. Of PES's variables three words differ: two addresses of Windows functions and one of a function in our own
program. All else that differs is in the import slots, `.impdata`, the gaps between sections and two flags.

So the differing functions and words that run have no effect on these matches. For those that never ran, nothing is shown.

## 5. What was tried

| tried | result | what it rules out |
|---|---|---|
| library from the exe, start state from the picture (29-12-26) | fault in frame 1235 (C) | the start state alone |
| library from the picture, start state from the exe | fault in frame 1235 (C) | the library alone |
| library from the picture, exe state with the picture's 2,941 differing `.impdata` bytes (test only) | all 65,546 frames; only the three officials' numbers differ, as between two starts from the picture (C) | anything outside `.impdata` |
| library from the exe plus only the 12 changed functions, or only the 38 constant readers, from the picture | still faults (C) | either group alone is enough |
| an earlier trial: a whole match from the exe equal to the picture's | wrong reading: its start state held all of its own memory, so the exe's bytes were hardly used (C) | |

Checked again (C): two of the 12 changed functions run, `0x143F0826D` (first in frame 1235, where the match with the exe's library faults) and
`0x144132308` (first in frame 767, where the match with the exe's library and state faults).

Findings that hold (C): the two builds translate 76,721 functions; 50 differ, 38 only in constants and 12 in instructions. `pes_match` writes over the
entry of one of the 50 (`0x144612E20`) with its own code in both builds. 25 words of `.impdata` that differ are read at a fixed address, by 185
functions; some of these words may only be scratch space of the protection's code (INF).

## 6. More checks, and what is open

- A match recorded with the replay of the pause and a change of men, then repeated from its file: "the same match as recorded, 2-1" (C).
- A match through the game itself (Godot, without a window): the game made its start state from the exe, played to 2-0, and the match repeated from its
  file was the same (C).
- After the picture was taken out: the shoot-out and the 10-minute match again, 128,977 frames, no difference; 475 tests pass; `pes_match.exe` and
  `pes_match_emulate.exe` build (not run) (C).
- Open: no match has reached the 23 functions that stop with a message (three of them pieces of the two we replaced). If one does, the message names it.
- Match files written before this change name the program by another number and are refused.
