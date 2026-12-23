# The library of a whole PES frame, from one command

`pes_match` runs PES's own match from `libpestranslated.a`: the functions of `tools/dev/translate/layer_addresses.txt` (67,797 on 23-12-26),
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

The CMake target `pes_layer` exists when `PES_EXE` is given and `GF_PES_FRAME_LAYER` is empty; a plain `cmake --build build` builds neither it
nor `pes_match`. `GF_PES_FRAME_LAYER=FILE` links a library that is already made, and `pes_match` is then part of a plain build, as before.
The default job count is `CMAKE_BUILD_PARALLEL_LEVEL`, else every core.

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

Every function is a weak symbol: a program that defines `pes_fn_<VA>` itself has its own in place of PES's, for every caller, with nothing named
in the build. The mark is in the generated text, not put on by `objcopy` afterwards: clang++ at -O1 inlines a small function into the
callers of its unit and drops calls of an empty one, and those callers would keep PES's. A function translated twice gives no link error any more;
`layer_list.py` refuses a list that names an address twice.

## Time and size

Ryzen 7 5800X3D, 5 jobs, `nice`, other work on the machine:

| run | time | compiled |
|---|---|---|
| clean directory, 67,035 functions | 320 s | 1,026 of 1,026 units |
| nothing changed | 0.4 s | 0 |
| 179 addresses more | 199 s | 30 of 1,030 units |
| every unit's text changed, 67,797 functions | 310 s | 1,043 of 1,044 units |

Any change of the list or the translator translates everything again; the dispatch table alone compiles for about 100 s on one core. The library
is 208 MB, the directory about 1 GB. An interrupted run keeps the units it finished compiling; an interrupted translation starts over.

## A new address

A run that reaches a function the layer lacks ends with `untranslated` and the address. Then either of

- `tools/dev/translate/grow_layer.py --exe "$PES_EXE" VA...` adds the address and all it needs to the list: what it calls and jumps to, the
  tables in data it goes through, a label's body, and the packed addresses a function ending in one of the packer's computed rets loads.
  Then build again;
- `cmake --build build --target pes_match_grow`: the same program, but where its match reaches such a function it runs the line above, compiles
  the functions into a library (`build/pes_layer/grow`), loads it and plays on. 2 to 4 s for each. The list is up to date when the run ends, and
  the next build of the layer holds everything the run needed.

`layer_list.py --exe "$PES_EXE" LAYER_DIR...` takes every `pes_fn_<VA>.cpp` below directories of a hand-made layer into the list.
Addresses are only added; one that is wrong is deleted by hand. A piece that does not translate (a decoy of the packer, or an instruction the
translator lacks) is named and left out.

Known limit: a direct call to a function outside the set is written without its return address, so a match that grows one there runs on with a
shifted stack. In a list closed over calls, as these tools keep it, no such call exists; deleting a called function from the list makes one.

## Checked, 23-12-26

- The `pes_fn_` symbols of the library are the list, each defined once (`nm`).
- With weak functions, and with twelve functions taken from the list and eight grown back while the match ran: 2,000 frames equal again.
- `pes_match` of 01bf26ddb, linked with this library and with the hand-made one of 19:32, from the same state: 2,000 frames, the same bytes except
  `MatchDebug::frame_ms`, the measured time of the frame, which differs between two runs of one program too.
- 372 functions have another text than in the hand-made layer, all in one way: a jump written there as missing is a call here, because its
  target was translated later. `pes_match` sent those through the dispatch table to the same function.

Not checked: a second user's dump. 42 listed functions begin in pages of `.impdata` that hold state words and differ between launches; the
hash does not cover those pages, so their text could differ there. The hand-made library of 19:32 held some functions twice and linked only with
`--allow-multiple-definition`.
