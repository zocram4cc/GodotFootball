# Handover: building and playing from `PES2021.exe` alone (branch `ExeDirect-wip`)

The goal (owner, 30-12-26): `PES2021.exe` as it is on disk is the only program file the build, `make_state.py`, `pes_match` and our analysis use.
No memory picture (`dump_image.py`). (C) marks what was measured, (INF) what is inferred.

## 1. Where it stands

- Works from the exe alone (C): laying the program out in memory, translating all listed functions, linking `pes_match`, PES's own start up to its menu.
- Does not work (C): playing a match from the exe alone.
- What is missing is down to (C, one match: 701 v 702, seed 3): **three functions of the library** (`0x144132308`, `0x143F0826D`, `0x1441350D2`)
  and **four bytes of memory at `0x15B17879C`**. All lie in `.impdata`, the copy protection's section, and the running game holds other bytes there
  than the file.
- Exact stop (C): library from the exe except those three, start state from the exe → segmentation fault in match frame 1235, reading
  `0x255f2ce7dc`, an address that is nowhere mapped. The call chain is in section 4a.
- Not allowed, and not tried: unpacking, decrypting or running the protection to get bytes. The way is our own C++ for what the match needs.

## 2. How to reproduce

Variables: `REPO` (a checkout of branch `ExeDirect-wip`), `PES_ROOT` (the PES 2021 folder), `PYENV` (a Python with `capstone` and `unicorn`),
`WORK` (a folder with a few GB free).

```bash
cd "$REPO"; git submodule update --init
export PES_EXE="$PES_ROOT/PES2021.exe" GF_DIFF_PYTHON="$PYENV/bin/python"
cmake -S . -B build -G Ninja -DPES_EXE="$PES_EXE"
cmake --build build
cmake --build build --target pes_match pes_match_emulate
python3 tools/pes21_import/make_state.py "$PES_ROOT" "$PES_EXE" "$WORK/state" --program "$REPO/build/apps/pes_match_emulate"
./build/apps/pes_match_emulate "$WORK/state" "$PES_EXE" "$PES_ROOT" --home 701 --away 702 --seed 3 --level 5 --minutes 10 --night 1 \
  --season 0 --weather 0 --injuries 1 --substitutions 3 --stadium 29 --one-match > "$WORK/frames.bin"
```

Expected: `make_state.py` ends without output and leaves `$WORK/state`; the match writes `pes_match: frame N: Segmentation fault at ...` and stops
(with the three functions of section 1 taken from the picture, N is 1235).
Teams 701 and 702 are the 4chan Cup's; any two teams of your install will do for reproducing the fault.

To compare with the picture (a test reference only): build with `PES_EXE` set to the picture and make a second state from it. Library and state
may be mixed, which tells the two apart.

## 3. The functions that differ

"Named by" lists translated functions that call it directly or hold its address; most are reached through computed jumps, so the list is not complete.

| function | section | named by | differs in | runs: start / match (first frame) | what it does | state |
|---|---|---|---|---|---|---|
| `0x14252E758` | .trace | none found | instructions | start no / match no | not read yet | open |
| `0x143F0826D` | .impdata | none found | instructions | start no / match ≥2 (first final frame 1235; 4 of 5 runs) | not read yet | open |
| `0x143F230A0` | .impdata | none found | constant from `0x1449BBCB0` | start no / match ≥1 (first final frame 30535; 3 of 5 runs) | not read yet | open |
| `0x143F3D5F0` | .impdata | none found | constant from `0x14EC029BB` | start no / match no | not read yet | open |
| `0x143F56560` | .impdata | none found | constant from `0x1442B6534` | start no / match ≥4 (first final frame 8843; 4 of 5 runs) | not read yet | open |
| `0x143FB5E20` | .impdata | none found | constant from `0x14EB21DFC` | start no / match ≥2 (first final frame 34439; 4 of 5 runs) | not read yet | open |
| `0x143FE1E94` | .impdata | address: `0x14415B290`, `0x15B00C820`, `0x15B099D90` +3 | instructions | start no / match no | not read yet | open |
| `0x1440ECF40` | .impdata | address: `0x14420CBCB` | constant from `0x1449BBCB0` | start no / match ≥128 (first so2 frame 52744; 2 of 5 runs) | not read yet | open |
| `0x1440F35F0` | .impdata | none found | constant from `0x1449BBCB0` | start no / match ≥128 (first so2 frame 52744; 2 of 5 runs) | not read yet | open |
| `0x144132308` | .impdata | none found | instructions | start no / match ≥2 (first final frame 767; 4 of 5 runs) | not read yet | open |
| `0x1441350D2` | .impdata | none found | constant from `0x14406C150`, `0x15B6E4BC3` | start no / match ≥2 (first final frame 767; 4 of 5 runs) | not read yet | open |
| `0x14415B6EE` | .impdata | address: `0x143F28320`, `0x1440C63B0`, `0x144614910` +12 | instructions | start no / match no | not read yet | open |
| `0x14416D060` | .impdata | none found | constant from `0x1442B6534` | start no / match ≥4 (first final frame 6979; 4 of 5 runs) | not read yet | open |
| `0x14417D0C0` | .impdata | none found | constant from `0x1449BBCB0` | start no / match ≥2 (first final frame 1279; 4 of 5 runs) | not read yet | open |
| `0x1442D8390` | .impdata | none found | constant from `0x1449BBCB0` | start ≥2 / match no | not read yet | open |
| `0x14445F7EC` | .impdata | address: `0x1448FB5A0`, `0x1448FB609`, `0x1448FB623` +6 | instructions | start no / match no | not read yet | open |
| `0x1444C7C10` | .impdata | none found | constant from `0x14EC029BB` | start ≥1 / match no | not read yet | open |
| `0x144612E20` | .impdata | none found | constant from `0x15B5574C9` | start no / match no | not read yet | done: `pes_match` writes over its entry |
| `0x144841ED0` | .impdata | none found | constant from `0x1449BBCB0` | start ≥1 / match no | not read yet | open |
| `0x1448FC840` | .impdata | none found | constant from `0x1449BBCB0` | start no / match ≥2 (first two frame 28268; 1 of 5 runs) | not read yet | open |
| `0x1448FC8C7` | .impdata | address: `0x1448FC840`, `0x1448FC8F8`, `0x1448FC909` +7 | constant from `0x1449BBCB0` | start no / match no | not read yet | open |
| `0x1448FC8F8` | .impdata | address: `0x1448FC840`, `0x1448FC8C7`, `0x1448FC909` +7 | constant from `0x1449BBCB0` | start no / match no | not read yet | open |
| `0x1448FC909` | .impdata | address: `0x1448FC840`, `0x1448FC8C7`, `0x1448FC8F8` +7 | constant from `0x1449BBCB0` | start no / match no | not read yet | open |
| `0x1448FC90E` | .impdata | address: `0x1448FC840`, `0x1448FC8C7`, `0x1448FC8F8` +7 | constant from `0x1449BBCB0` | start no / match no | not read yet | open |
| `0x1448FC930` | .impdata | address: `0x1448FC840`, `0x1448FC8C7`, `0x1448FC8F8` +7 | constant from `0x1449BBCB0` | start no / match no | not read yet | open |
| `0x1448FC9C2` | .impdata | address: `0x1448FC840`, `0x1448FC8C7`, `0x1448FC8F8` +7 | constant from `0x1449BBCB0` | start no / match no | not read yet | open |
| `0x1448FC9D7` | .impdata | address: `0x1448FC840`, `0x1448FC8C7`, `0x1448FC8F8` +7 | constant from `0x1449BBCB0` | start no / match no | not read yet | open |
| `0x1448FCA2E` | .impdata | address: `0x1448FC840`, `0x1448FC8C7`, `0x1448FC8F8` +7 | constant from `0x1449BBCB0` | start no / match no | not read yet | open |
| `0x1448FCA4D` | .impdata | address: `0x1448FC840`, `0x1448FC8C7`, `0x1448FC8F8` +7 | constant from `0x1449BBCB0` | start no / match no | not read yet | open |
| `0x1448FCA73` | .impdata | address: `0x1448FC840`, `0x1448FC8C7`, `0x1448FC8F8` +7 | constant from `0x1449BBCB0` | start no / match no | not read yet | open |
| `0x144946050` | .impdata | none found | constant from `0x1449BBCB0` | start no / match ≥1 (first so1 frame 34121; 1 of 5 runs) | not read yet | open |
| `0x144946084` | .impdata | address: `0x144946050` | constant from `0x1449BBCB0` | start no / match no | not read yet | open |
| `0x144946144` | .impdata | address: `0x144946050` | constant from `0x1449BBCB0` | start no / match no | not read yet | open |
| `0x144946166` | .impdata | address: `0x144946050`, `0x144946144` | constant from `0x1449BBCB0` | start no / match no | not read yet | open |
| `0x144946172` | .impdata | address: `0x144946050`, `0x144946144`, `0x144946166` | constant from `0x1449BBCB0` | start no / match no | not read yet | open |
| `0x144946179` | .impdata | address: `0x144946050`, `0x144946144`, `0x144946166` +1 | constant from `0x1449BBCB0` | start no / match no | not read yet | open |
| `0x1449461A7` | .impdata | address: `0x144946050`, `0x144946144`, `0x144946166` +2 | constant from `0x1449BBCB0` | start no / match no | not read yet | open |
| `0x1449461AE` | .impdata | address: `0x144946050`, `0x144946144`, `0x144946166` +3 | constant from `0x1449BBCB0` | start no / match no | not read yet | open |
| `0x1449461E1` | .impdata | address: `0x144946050`, `0x144946144`, `0x144946166` +4 | constant from `0x1449BBCB0` | start no / match no | not read yet | open |
| `0x144A61270` | .impdata | none found | constant from `0x15B5574C9` | start ≥2 / match no | not read yet | open |
| `0x144A994A0` | .impdata | none found | constant from `0x1442B6534` | start ≥2 / match no | not read yet | open |
| `0x144AC9EF0` | .impdata | none found | constant from `0x1442B6534` | start no / match no | not read yet | open |
| `0x144AED900` | .impdata | none found | constant from `0x1449BBCB0` | start no / match no | not read yet | open |
| `0x14EA7B09D` | .impdata | address: `0x1448F2FE0`, `0x1448F302E`, `0x1448F3061` +3 | instructions | start no / match no | not read yet | open |
| `0x15AB9A0F0` | .impdata | address: `0x15595BAF0` | instructions | start no / match no | not read yet | open |
| `0x15AEAF114` | .impdata | address: `0x143F667C0`, `0x144903170`, `0x144903203` | instructions | start no / match no | not read yet | open |
| `0x15B00C820` | .impdata | none found | constant from `0x1449BBCB0` | start no / match no | not read yet | open |
| `0x15B123375` | .impdata | address: `0x144132308` | instructions | start no / match no | not read yet | open |
| `0x15B17879C` | .impdata | address: `0x143F0826D` | instructions | start no / match no | not read yet | open |
| `0x15B42757C` | .impdata | address: `0x143F24070`, `0x143F546F0`, `0x14402FDA0` +13 | instructions | start no / match no | not read yet | open |

Run counts (C): each of these functions carried a counter in a library built from the picture; "≥n" is the last power of two reached. Runs: PES's own
start, a 10-minute match, a cup final with goals, two drawn matches with and without a shoot-out, and two matches in one run. 17 of the 50 run: 12 in
matches, 5 only in PES's start. Of another 183 functions that read a differing word of `.impdata`, 58 run.

## 4. What the match needs from each open function

Not worked out yet. Section 3 says which functions run; this section follows for those that do.

## 4a. The exact stop

Being measured again on the current branch (`origin/main` was merged in on 30-12-26).

## 4b. Test builds since 30-12-26 (the picture as test reference only)

"Three from the picture" is a library translated from the exe in which the three functions of section 1 are the picture's translation.

| library | start state | result |
|---|---|---|
| three from the picture | picture | all 65,546 frames equal the reference (C). So none of the other 47 differing functions changes this match, though several run in it. Which of the three is needed on its own: not yet tried |
| three from the picture | exe (PES's start runs and reaches its menu) | fault in frame 1235 (C) |
| three from the picture | exe, with the picture's bytes in all 555 places of `.impdata` that differ | passes frame 2,000 (C) |
| three from the picture | exe, narrowed down place by place to the fewest that pass frame 2,000 | only the 4 bytes at `0x15B17879C` (C). Not yet played to the end |

The only translated function that names `0x15B17879C` is `0x143F0826D`: it loads the address into a register. Who reads the four bytes is not known yet.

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

## 6. Next step

Read the 17 that run and write our own C++ for them, starting with `0x144132308` and `0x143F0826D`; then the readers that run.
