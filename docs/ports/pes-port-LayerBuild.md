# The library of a whole PES frame, from one command

`pes_match` runs PES's own match from `libpestranslated.a`: the functions of `tools/dev/translate/layer_addresses.txt` (70,719 on 24-12-26),
translated to C++ from the user's own image and compiled. The library and the C++ hold constants of that image: they stay in a build directory.

```
export PES_EXE=/path/to/pes_full.bin          # the dump, tools/pes21_import/README.md
export GF_DIFF_PYTHON=/path/to/python         # a Python with capstone; without it, python3
tools/build_pes_layer.sh --exe "$PES_EXE" --out DIR [--jobs N]
```

or through CMake, which runs the same command first:

```
cmake -S . -B build -G Ninja && CMAKE_BUILD_PARALLEL_LEVEL=5 cmake --build build --target pes_match
```

A link that ends at `undefined reference to pes_layer_layout_N` has a library made before `PesState`'s layout changed: build the
library again.

The CMake target `pes_layer` exists when `PES_EXE` is given and `GF_PES_FRAME_LAYER` is empty; a plain `cmake --build build` builds neither it
nor `pes_match`. `GF_PES_FRAME_LAYER=FILE` links a library that is already made, and `pes_match` is then part of a plain build, as before.
The default job count is `CMAKE_BUILD_PARALLEL_LEVEL`, else every core.

## The two forms of the library

By default the library is built for speed: a function keeps the registers in its own variables, and reads and writes PES's addresses
directly (`-O2`). That needs the match's memory to lie at PES's addresses, as it does in `pes_match` and `pes_match_emulate`.

The check builds need to see what is read and written, so they use a second library, built with `--by-lookup`: every access goes
through a lookup that records it. A match runs about three times as slow with it (`pes-port-SimSpeed.md`, section 0).

| program | library | CMake builds it as |
|---|---|---|
| `pes_match`, `pes_match_emulate`, the heap and weather tests | default | `pes_layer` |
| `pes_match_check`, `pes_match_reads`, `pes_ball_flight_check`, the test `pes_layer_answers_like_pes` | `--by-lookup` | `pes_layer_check` |

CMake builds `pes_layer_check` only when one of these is asked for. A library you already have is named with
`GF_PES_FRAME_LAYER=FILE`, or `GF_PES_CHECK_LAYER=FILE` for the second form. A link that ends at
`undefined reference to pes_layer_built_with_by_lookup` gave a check program the default library.

`--cxxflags=FLAGS` adds compiler flags, for measurements.

## What it does

1. Compares the image with the one the list was made for (its first line). The hash leaves out what differs between two dumps of the same game:
   `.data`, the sites the game patches in itself, `.impdata`'s volatile pages. Another image, or a file that is none, ends it with one sentence.
2. Translates every listed address with the translator of the checkout, all under one set, so each links every other. An address that does not
   translate ends the build with its name.
3. Writes the dispatch table and groups the functions, about 64 to a unit, in `DIR/units`.
4. Compiles the units with clang++ into `DIR/obj` and archives them. Units and objects are named by the hash of what they are made from.

A function that `CMakeLists.txt` wraps (`--wrap`) is a unit of its own: the linker redirects only calls from other objects. With 0x1414A8790 (a
file is opened) beside its caller, a goal's scene never got its files and the match ran differently from the next scene on. The list of wraps is
read from `CMakeLists.txt`, so a new one needs a new library: build it from the checkout that holds the wrap.

A function that `pes_match` defines itself (`void pes_fn_<VA>(PesState& s) {` in apps/, or `PES_REPLACE` in a `src/pes/*/pes_adapter.cpp`) is made
a weak symbol: the program's own is then everybody's. Only those: any other function defined twice stays a link error. The mark is in the
generated text, not put on by `objcopy` afterwards: clang++ at -O1 inlines a small function into the callers of its unit and drops calls of an
empty one, and those callers would keep PES's. PES's version stays in the library as `pes_generated_<VA>`, for the check builds.

## Time and size

Ryzen 7 5800X3D, 5 jobs, `nice`, other work on the machine:

| run | time | compiled |
|---|---|---|
| clean directory, 68,057 functions | 364 s | 1,048 of 1,048 units |
| clean directory, 67,035 functions | 320 s | 1,026 of 1,026 units |
| nothing changed | 0.4 s | 0 |
| 179 addresses more | 199 s | 30 of 1,030 units |

A change of the list translates only the groups it touches: `DIR/runs` keeps each group's text with every address the translator asked the list
for and the answer. A change of the translator (any `tools/dev/translate/*.py` but the tests) or of the image translates all of it again, 2 minutes
with 4 jobs, and compiles what came out different. An object is named by the headers its unit includes, so a change of `pes_native.hpp` compiles
the dispatch table and nothing else. The table is a sorted array: 2 s to compile, where a switch of 70,000 cases took 100 s. The library
is 211 MB, the directory about 1 GB. An interrupted run keeps the groups it translated and the units it compiled.

## A new address

A run that reaches a function the layer lacks ends with `untranslated` and the address. The emulator build goes on there: it runs PES's own code
on the match's memory and writes every such address to the file `PES_FOUND` names, so one run finds them all. Then one batch:

```
cmake --build build --target pes_match_emulate
PES_FOUND=found.txt build/apps/pes_match_emulate STATE "$PES_EXE" "$PES21_ROOT" >/dev/null   # or the scene with --pes-program
"$GF_DIFF_PYTHON" tools/dev/translate/grow_layer.py --exe "$PES_EXE" $(sort -u found.txt)
cmake --build build --target pes_match
```

The target exists when CMake finds unicorn: in the Python that `GF_DIFF_PYTHON` names (`pip install unicorn==2.1.1`) or in the system. `grow_layer.py`
adds the addresses and all they need: what they call and jump to, the tables in data they go through, a label's body, and the packed addresses a
function ending in one of the packer's computed rets loads. It takes a single address from the `untranslated` line as well.

`layer_list.py --exe "$PES_EXE" LAYER_DIR...` takes every `pes_fn_<VA>.cpp` below directories of a hand-made layer into the list.
Addresses are only added; one that is wrong is deleted by hand. A piece that does not translate (a decoy of the packer, or an instruction the
translator lacks) is named and left out, and so is an address a model of the translator answers for (`stubs.json`): only the emulator runs its code.

Behind the packer's code the file names more than the places the match asked for: also every place that code jumps to in the emulator. Such a
function goes on by a conditional branch out of its own body as often as by a computed ret. `grow_layer.py` does not follow those by itself: from
the 1,459 functions of the first new match they lead to 743 more, then 978, 1,701, 2,722, 4,299 and so on, decoys nearly all.

A call to a function outside the list would be written without its return address, and a match that grew one there would run on with a shifted
stack. The build refuses such a list and names the function (`outside_calls`). Calls inside the packer's decoys, whose targets are no code, stay aborts.

Give it only files of runs that ended well. Once a run goes astray the emulator walks through decoys and names every one: with the files of ten
crashed runs the list grew by 12,367 functions, with those of the three good runs after them by 117.

## Code by hand in the place of PES's

`src/pes/ball_flight` is the first subsystem written by hand to be read and changed. Its 3 entry points take the place of 22 functions: the 3, and
19 that only they reached (2,735 generated lines; 620 by hand, structs and adapter included). How it went, for the next one:

- Cut where PES calls in, not function by function. The track's 16 small virtual methods, their loop and their objects on the stack became one loop.
  The callers and the tables of pointers say what else reaches a function; one that is reached from elsewhere stays.
- Read the instructions, not the generated text or a decompiler's: they are shorter, and the order of the operations is in them. docs/re had the
  offsets and the game's own names for the constants (its developer loader reads them from JSON); where two reports name a table differently, how the code uses it decides.
- What has to be kept for equal bits: the order of every sum and product, a value divided and multiplied by the same number, a speed worked out
  again from the distance, and `x + 0` (it turns -0 into 0). What can go: everything on the stack, copies, `x - 0`.
- Compare on random states before the match. A match reaches what it happens to reach; the random check takes seconds, runs every line (gcov) and needs
  no recorded state. Both need PES's memory behind the arguments, so list what the function follows (globals, registries) first.
- Good next ones have few entry points, write to few records and call nothing of PES. Code that calls back into PES needs those calls made
  through the state as PES makes them, which the check does not yet show an example of.

## Checked, 23-12-26

- The `pes_fn_` symbols of the library are the list, each defined once (`nm`).
- `pes_match_emulate` with the list of 68,409: 2,000 frames of one state and 1,500 over the half-time restart equal those of `pes_match`. No address was
  missing in them, `PES_FORGET` included, so the emulator did not run and the batch above, from `PES_FOUND` to the list, is not tried yet.
- `pes_match` of 01bf26ddb, linked with this library and with the hand-made one of 19:32, from the same state: 2,000 frames, the same bytes except
  `MatchDebug::frame_ms`, the measured time of the frame, which differs between two runs of one program too.
- The ball by hand: 2,000 frames equal; `pes_match_check` 18,217 calls, `pes_ball_flight_check` 2,100,000, none differing. With twice the air's
  density the check names the differences, and the ball flies another path.
- 372 functions have another text than in the hand-made layer, all in one way: a jump written there as missing is a call here, because its
  target was translated later. `pes_match` sent those through the dispatch table to the same function.

Not checked: a second user's dump. 42 listed functions begin in pages of `.impdata` that hold state words and differ between launches; the
hash does not cover those pages, so their text could differ there. The hand-made library of 19:32 held some functions twice and linked only with
`--allow-multiple-definition`.

## Next by hand: the referee (read, nothing written yet)

What the instructions say; not run or compared. Meaning and names: `docs/re/pes-re-duels-fouls.md`.

- PES calls in at 0x14050E4A0 (match events: 0xA ball out, 0xF contact, 0x14), 0x14050B490 (each frame), 0x14050DE50 (late card). The whistle
  0x14050E770 has other callers too, so it stays replaceable by itself. About 35 functions, 6,500 instructions.
- The contact decision is 0x1405B7470 (judge, victim, fouler). Points = angle (0x143F738A0) + speed (0x143FA8420) + action (0x1405B6D40), as a byte.
- Thresholds, written by 0x143FA8760: foul 40, card 80, red 110; foul 60 in the penalty area. 0x143F71690 makes the level: 0 none, 1 foul, 2 foul
  above the middle of foul and card (kept as a warning), 3 yellow, 4 red. A warning not older than 45 minutes adds a third of its points.
- Speed: 2 to 30 km/h between the two men gives 0 to 30. Action: slide, late kick or block 35, pull 30, tackle 5, 15 or 25; more when the victim falls.
- 0x143F738A0 also swaps a byte at 0x14494F328 (the packer's, no meaning): a check has to leave it out.
- Calling back into PES: push a return address that stands behind a CALL (the one at entry does), call `pes_fn_<VA>(s)`, add 8 to rsp. Objects that
  PES fills lie on PES's stack, below the entry's rsp. First use: the replay snapshot in 0x1405B8000.
- First step: `src/pes/pes_check.cpp` has to keep the old bytes beside the store log and undo all PES's function wrote before ours runs. Today it
  restores only the `written` ranges, so what a call back writes would be there twice. Then `src/pes/referee/`, the contact decision first.

## A new match, 24-12-26

The match PES loads itself (`pes-port-KickOff.md`), in the release build. The list grew by 1,461: the 748 addresses the emulating runs had asked for, with
what they call 1,406; one constructor written by hand (0x140A6F410); then 54 in three rounds of the emulator on the new layer. Every one translates.
Left out: 0x14159F3E0 (the stack cookie's check, a model that does nothing) and 0x1415A6CA8 (CRI's file loader is made, answered by the
program's file service).

That service was wrong for one caller. When a match loads, the sound makes a stream reader (0x1422A7840) and writes into the loader it gets;
the service's object is not one, and the run ended in 0x1415A73E4. This caller now gets PES's own loader (`__wrap_op_create` in `apps/pes_match.cpp`).

Checked: `pes_match` without the emulator, 7,500 frames from the rematch state, 1,135 of them after the kick-off's state is through (frame 6513): the
same bytes as the emulating build linked with the older layer, except `frame_ms` and the commit. 39 s, against 44 s with the emulator running what
was missing. With two other teams (`--home 743 --away 757`) nothing is missing up to owner state 0xB step 3, where the development build waits as well (the
advertising boards); 131 functions more were needed for that.

`tools/dev/compare_frames.cpp` compares two recordings part by part.

### To the final whistle

`pes_match` without the emulator, from the kick-off of the new match: both halves, six goals and their replays, 3:3 at the whistle (62,381 frames, about 11
minutes), no function missing, no stop. Another match, saved shortly before its end at 2:4, ends in owner state 0x11 and stays there, as nobody is there to
leave it (`0x1050005`).

A draw here goes straight to the shoot-out (period 9, owner state 0x14): PES asks for the kickers with `0x105002B` and goes on at `0x105002F`, which
`pes_match` answers. From a state shortly before that whistle the release build plays the shoot-out to its end (11,358 frames, the same as the development
build) and stops in owner state 0x11.

Two other teams from the state without a match (743 against 757, seed 0), release build: both halves to the whistle, 1:1. The 51,157 frames up to
the shoot-out's question are those of the development build with the older layer, except `frame_ms` and the commit; that build was one from before the
question was answered, and waits there. 721 against 749 kicks off and plays.

## One match after another, 24-12-26

The orders `leave` and `match HOME AWAY` (`pes-port-CoachMode.md` 5) take the match down and load the next. Two things stood in the way, both only after a
match that PES had loaded itself:

- A crash in state 0x15 step 8 (`0x1403AD440`). Strings of the match's sounds come from the pool entries `pes_match` answers from its own heap, and are given
  back at `0x14038E6F0`, PES's allocator, whose cache of free blocks then held blocks of ours. That entry now returns them to the heap they are from.
- No frames of the second match. The ball was looked for by its type in the 0x400 bytes behind the match's camera listener, and lay there only as a neighbour
  on the heap. It is in the object the listener points to at `+0x40`, at `+0x118` (seen in the captured match and in two loaded ones).

A state saved with an older program (those of 23-12-26 up to 22:40) cannot load another match: its owner waits in state 0xB step 3 for the lists of PES's
two file threads to be empty (`0x14149ACB0`; `+0x50` of the thread counts, `+0x48` is the list's head). `pes_match` did not yet take out what it had read, so
such a state brings hundreds of files that are long gone; all else that step asks for is ready. With both lists emptied by `set` lines in its `start.txt` (each
writes 4 bytes: a pointer needs two) the next match loads and kicks off. A capture left now after 400 frames has no such rest and loads the next match as well.

Checked in one run of the release build from the state without a match (seed 0): 743 against 757, 1:1, the shoot-out to its end (owner state 0x11 at frame
67,860), `leave`, `match 721 749`, their kick-off and play. No function was missing.

The second leaving in one run ended in a call to address 0 (`0x1408CCA30`, the destructor of `match::mob::PropMain`, whose child had a vtable word of 0). Cause:
the setter written by hand for `0x14042BBF0` stored `match::BallControl` in the record listener without counting itself as a holder (`+8` of the object), while
the listener's destructor `0x14042B8E0` gives it back. Six holders gave back, five had been counted: the first leaving freed the block twice, our heap then
handed it out twice, and the next match's prop and another object shared it. The setter now does what its readable sibling `0x14042BC10` does. For any other
function written by hand that keeps a pointer: look in the destructor whether it is given back.
Checked: three matches (757-721, 758-721, 759-721, seed 0) loaded, played for about 330 frames and left in one run, development and release build, ending in
owner state 0; their frames are the same. No block of our heap was freed twice in it (before: one at each leaving).

Read for the same mistake, 24-12-26: every 8-byte store in `src/pes/guarded/` and `apps/pes_match*.cpp`. No other one keeps a counted object as far as the code
says: the rest are tables, plain memory (`0x141888DB0`, `0x141A0BEA0`), a value (`0x140A57160`) and an owner pointer in a part of that owner (`0x141453F30`,
`0x14144C330`). Those two are parts of the object whose constructor (`0x14144C810`)
hands them itself, as it does to the readable part `0x14144C1A0`, which stores it without a count;
the object's destructor `0x14144C8C0` calls the empty `0x141794410` for both. Objects PES builds from several handwritten pieces were not followed.

A saved state keeps the counts of the program that loaded its match. `states/draw`, `kickoff`, `kick`, `kick757`, `shootout` and `shootout2` were saved before the count above
was right: their `match::BallControl` (match `+0x7B0`) says 5 holders, the captured match's says 6. Leaving their match still frees it twice, and the
leaving after that stops on the call to 0 (seen from `draw`: shoot-out to its end, 758-721, leave). With the count set to 6 by a line `set ADDRESS 6` in the state's
`start.txt` the same run frees no block twice and leaves both matches.

With a match the current program loads itself it does not happen. One run of the release build from the state without a match (seed 0, a temporary check of our heap
for blocks freed twice): 743-757 to the end of its shoot-out, 758-721, 759-721, all three left; no block freed twice, no stop.
