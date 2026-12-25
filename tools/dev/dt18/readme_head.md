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
| constant_positionCK.bin | 10 | hardly: where the men are put when a corner or free kick is loaded or repeated, not in play |
| constant_positionPK.bin | 5 | hardly: the same for penalties, for the first instants of each one in a shoot-out |
| constant_shootAging.bin | 21 | no: scripted situations for Konami's own test of the shot-block motions |
| constant_stadium.bin | 84 | no for the play: free space around the pitch of each stadium, for walk-on scenes and throw-in and corner run-ups |
| constant_tutorial.bin | 2 | only in training |
| constant_tutorialConsole.bin | 26 | only in training |

The 4cc patch replaces three of them: constant_match, constant_player and constant_team.

## How to read a page

- **For the patch** says what the values of the installed 4cc table that we looked at do, and what some other values would do. If you have another
  version, `tools/dt18_atlas.py` shows yours.
- **in file** is the offset inside the object's record in the unpacked `.bin`; **in memory** the offset inside the object in the
  running game (the first field lies at +0x8, behind the class pointer). They differ where bools are packed and where lists
  lie apart.
- **state**: *live*; *read, switched off* (a `use` field of the same object is off in the stock file, so the value waits);
  *read, result unused* (the exe fetches the value, and what it makes of it goes nowhere);
  *read, no effect at stock*; *no reader found*; *not explained yet*.
- **read by** gives the start address of every function that loads the field, in the unpacked image of PES 2021 1.x that the
  rest of `docs/re` uses. An address is evidence: whoever doubts a line can open it there.
- Statements on a page are seen in code unless they say *measured*, *not proven* or *not known*. What follows for a whole match (more goals, fewer fouls) is reasoned from the calculation and proven only where *measured* stands. The words for what happens on the pitch are
  our reading of the calculation.
- One step of the match is 1/54 s. Abilities are the values in the match, 40 to 99, after condition and tiredness.

## How the readers were searched

1. **Names and offsets.** PES keeps, for each object, the loader of its own development JSON files next to the loader of the
   shipped records. Both were run in an emulator: the first gives name, type and place in memory of every field, the second
   the place in the file. `tools/dev/dt18/fieldmap.py`.
2. **The way in.** All objects hang in one registry with 234 places. There are two functions that hand out an object by its
   number (`141E5D4C0`, `141E5CA20`), called from 379 places. For each call the number was worked out; those that take it from a
   variable ask for a stadium, a tutorial or a position table. A third function, `141E5D430`, turns a **name** into a number; its list holds the
   fifteen position tables and nothing else.
3. **From there** the pointer is followed through registers, the stack, calls and returned values, and each load through it is
   noted with object, offset and instruction, whole-block loads and indexed loads included. `tools/dev/dt18/readers.py`. Where a value is only
   **copied**, the copy was followed too: many copies are never looked at, and those fields are marked *read, result unused*.
4. **Kept pointers.** In a memory image of a running match the addresses of all objects were searched as values. Outside the
   registry and dead stack space only `cursor.o` is kept by somebody, and `trap.o` by a neighbour in the heap.
5. What remains out of sight: code that the copy protection runs in its own machine. A field marked *no reader found* could still be
   read there; nothing so far suggests it, and the pages say where a hard-coded twin of the value was found.

**Proof by running.** Our match repeats exactly: same teams, same seed, same pictures. The same match (extra time, a shoot-out, one foul, one change) was played from the real folder three times, 41,564 pictures each,
all the same, and then from a folder whose fields hold nonsense (`tools/dev/dt18/other_root.py`, `same_match.py`):

| nonsense in | outcome |
|---|---|
| the reader-less fields of `shoot`, `trap`, `grounderpass`, `flypass`, and 38 objects nobody seemed to ask for, the position tables among them | the same match but for the men's places at the beginning of each penalty of the shoot-out: the `positionPK` tables. That is how the third way in was found |
| 410 more reader-less fields, of 25 objects | **another match from picture 1,057 on.** Halving the list led to one field, `throughpass.searchLengthMin`, and from there to a fault in the search: functions with a very large stack lost their arguments. Mended; ten fields of `throughpass` got readers, no other object changed |
| the same without those ten: 1,411 fields of 52 objects, those *read, result unused* among them | the same match, 41,564 of 41,564 pictures |
| `shoot.normalShootGageMax` 70, as a control | another match from picture 5,064 on, 1:0 instead of 0:0 |

139 values without a reader were **not tested by a match**: their object is in the file, but we have not worked out at which place each value lies. They are 102 of `rating`, 28 of `teamEmotion` and nine others (three of `pes15Test`, two of
`feintCommand`, `animeAgingFreeMove.turnAngleNum`, `animeAgingKick.kickAngleNum`, `throughpass.marginFrame_max` and one of `ballplayer`). For them the statement rests on the search alone.

What this cannot show: a table that is used only at loading, in the menus or in a case that did not come up in that match. `injury.o` needs a match with an injury, which is still to be played.

**Two faults of the search, found by running.** It lost its arguments in functions with a very large stack frame (ten fields of `throughpass`), and it lost what lies behind a pointer when a function ends in a jump to another
(`basePosition.mfLineScore_adjustMax`). Both are mended, and the last kind of blind spot, calls through a table of functions and pointers stored elsewhere, was looked through by hand: ten calls and nine stores, none of which hands on a table with
an unread field. 

**The final proof.** With the mended search, all 14,855 values that it calls unread or without effect, and whose place in the file we know, held nonsense **at the same time**, every one of them really different from the installed value. The match was the
same as from the real folder: 41,564 of 41,564 pictures, in the ball, the men, the display, the cameras and everything else but load times. The partial runs in the table came before it; in them 655 whole numbers happened to hold the test value already.

A search that finds a reader is not yet an explanation, so the calculation was then read function by function, with the
decompiler, and checked in the machine code where the decompiler had to guess.
