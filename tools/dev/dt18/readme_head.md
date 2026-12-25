# The dt18 atlas

What every value of `common/match/constant/*.bin` (`Data/dt18_all.cpk`, and whatever an installed patch lays over it) does in
the match: who reads it, what is computed with it, what raising and lowering it changes, and where a number in the exe
overrules it. Made for people who tune these tables.

Values are not listed here. `python3 tools/dt18_atlas.py` reads them from your own install and prints each field with the stock
value, the installed value and the line from these pages.

## Progress

@@TOTAL@@

Lists count as one field (`normalShootGageMax[0..5]`). "With a reader" is the result of the search alone (see below). A field counts as explained only when the calculation at its
readers has been read; an object without a page is not explained, whatever the search found.
@@TABLES@@

## What dt18 holds

Nine files, nothing else:

| file | objects | is it a knob? |
|---|---|---|
| constant_player.bin | 36 | yes: kicks, touches, duels, dribbling, the keeper |
| constant_match.bin | 27 | partly: ball physics, cursor, throw-in, cameras; several tables that nothing reads |
| constant_team.bin | 16 | yes: positions, runs, marking, team concepts |
| constant_positionCK.bin | 10 | apparently not: where the men stand at corners by its names, but no code was found that asks for it |
| constant_positionPK.bin | 5 | apparently not: the same, for penalties |
| constant_shootAging.bin | 21 | no: scripted situations for Konami's own test of the shot-block motions |
| constant_stadium.bin | 84 | no for the play: free space around the pitch of each stadium, for walk-on scenes and throw-in and corner run-ups |
| constant_tutorial.bin | 2 | only in training |
| constant_tutorialConsole.bin | 26 | only in training |

The 4cc patch replaces three of them: constant_match, constant_player and constant_team.

## How to read a page

- **in file** is the offset inside the object's record in the unpacked `.bin`; **in memory** the offset inside the object in the
  running game (the first field lies at +0x8, behind the class pointer). They differ where bools are packed and where lists
  lie apart.
- **state**: *live*; *read, switched off* (a `use` field of the same object is off in the stock file, so the value waits);
  *read, result unused* (the exe fetches the value, and what it makes of it goes nowhere: as good as no reader for anyone who tunes);
  *read, no effect at stock*; *no reader found*; *not explained yet*.
- **read by** gives the start address of every function that loads the field, in the unpacked image of PES 2021 1.x that the
  rest of `docs/re` uses. An address is evidence: whoever doubts a line can open it there.
- Statements on a page are seen in code unless they say *measured* or *inferred*. The words for what happens on the pitch are
  our reading of the calculation.
- One step of the match is 1/54 s. Abilities are the values in the match, 40 to 99, after condition and tiredness.

## How the readers were searched

1. **Names and offsets.** PES keeps, for each object, the loader of its own development JSON files next to the loader of the
   shipped records. Both were run in an emulator: the first gives name, type and place in memory of every field, the second
   the place in the file. `tools/dev/dt18/fieldmap.py`.
2. **The way in.** All objects hang in one registry with 234 places. There are two functions that hand out an object by its
   number (`141E5D4C0`, `141E5CA20`), called from 379 places. For each call the number was worked out; the 25 that take it from a
   variable all ask for a stadium or a tutorial.
3. **From there** the pointer is followed through registers, the stack, calls and returned values, and each load through it is
   noted with object, offset and instruction, whole-block loads and indexed loads included. `tools/dev/dt18/readers.py`.
4. **Kept pointers.** In a memory image of a running match the addresses of all objects were searched as values. Outside the
   registry and dead stack space only `cursor.o` is kept by somebody, and `trap.o` by a neighbour in the heap.
5. What remains out of sight: code that the copy protection runs in its own machine. A field marked *no reader found* could still be
   read there; nothing so far suggests it, and the pages say where a hard-coded twin of the value was found.

**Not yet proven by running.** The test for it is prepared (`tools/dev/dt18/other_root.py`, `same_match.py`): the same match played from a
folder whose reader-less fields hold nonsense must give the same frames. Until it has run, *no reader found* means only that.

A search that finds a reader is not yet an explanation, so the calculation was then read function by function, with the
decompiler, and checked in the machine code where the decompiler had to guess.
