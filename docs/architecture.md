# How PES's match gets to the picture

Words used here:

- **image**: a dump of the running `PES2021.exe` (the file on disk is packed, so it cannot be used). `PES_EXE` points at it.
- **VA**: an address in that image, e.g. `0x141B4F730`. Functions are named by it.
- **logic frame**: one step of the match, 1/54 s of play.
- **layer**: a library of PES functions translated to C++.

```mermaid
flowchart LR
  PES[PES 2021 running] -->|dump_image.py| IMG[image]
  PES -->|capture tools| STATE[start state]
  IMG -->|translator| LIB[libpestranslated.a]
  LIB --> PM[pes_match process]
  STATE --> PM
  FILES[PES install files] --> PM
  PM -->|pipe: one MatchFrame per logic frame| GD[PesMatch, GDExtension]
  FILES --> GD
  GD --> SCENE[pes_match.tscn draws it]
```

## The translator

`tools/dev/translate/` turns x86-64 functions of the image into C++: `xlate.py` writes one function, instruction by instruction (`capstone`
decodes); `pdata.py` finds where functions begin and end; `gen_dispatch.py` writes the table that maps a VA to its C++ function for indirect calls.

A translated function is `void pes_fn_<VA>(PesState& s)`. `PesState` holds the CPU's registers; memory reads and writes go to the same addresses PES
used. Calls into Windows and the C runtime are replaced by small models (`import_stubs.json`, `stubs.json`, and the ones in `apps/pes_match.cpp`).
Constants of the image are written into the C++, so generated code of the whole frame stays in your build directory.

There are two layers. Do not confuse them:

| layer | where | made | used by |
|---|---|---|---|
| committed | `src/pes/translated` | by `gen_translated.py`, checked in | the older simulation, `pesfmt_dump`; `pes_match` uses its runtime headers |
| whole frame | `build/pes_layer` | from your image at build time | `pes_match` |

## The layer library

`tools/dev/translate/layer_addresses.txt` lists every function a PES match frame needs (about 68,000). Its first line is a hash of the image the
addresses belong to; another image is refused.

`tools/build_pes_layer.sh --exe "$PES_EXE" --out DIR [--jobs N]` (which runs `build_layer.py`) translates every listed function, groups them into
C++ files, compiles them with `clang++` and archives `DIR/libpestranslated.a`. CMake runs it before `pes_match` when `PES_EXE` is set;
`-DGF_PES_FRAME_LAYER=FILE` links a library that is already made instead. Details, sizes and times:
[ports/pes-port-LayerBuild.md](ports/pes-port-LayerBuild.md).

## The match program: `apps/pes_match.cpp`

```
pes_match STATE_DIR IMAGE [PES_ROOT]
```

It maps the captured memory and the image at the addresses they had in the game, which is why it is a separate process (inside Godot, some library
might already sit there). No page of PES's memory is executable: every instruction that runs is the program's own. Then, for each logic frame, it:

1. runs PES's frame (all players, referee, ball, team AI, match rules, cameras) in the translated C++, on one thread;
2. serves the files PES asks for (goal scenes, for example) from your install; this needs `PES_ROOT`;
3. gives the answers PES's menus would give, because the menus do not run: "continue" at half-time (after 600 logic frames), the game plan and
   "ready" before a restart;
4. reads what there is to draw and hear out of PES's memory and writes one `pes::MatchFrame` to its standard output.

Orders of the two coaches come in on its standard input, a line each ([ports/pes-port-CoachMode.md](ports/pes-port-CoachMode.md)).

The pipe is the clock: it computes ahead only as far as the reader lets it, and ends when the reader closes.

**Saving.** With `PES_SAVE="FRAME DIR"` in the environment it writes its state after logic frame `FRAME` into `DIR`, and that directory is a start
state again. 600 frames played after loading equalled the unbroken run.

### The start state

`STATE_DIR` holds:

| file | holds |
|---|---|
| `mem.bin` | the memory of a running PES, taken as it was about to run one frame (function `0x141B4F730`) |
| `native_ctx.bin`, `native_maps.txt` | that moment's registers and the page list; `tools/dev/translate/native_replay.py stack CAPTURE --image "$PES_EXE"` writes them into the capture directory |
| `start.txt` | lines `set ADDRESS VALUE`, `tick ADDRESS`, `at FRAME ADDRESS VALUE`: words the capture lacks and screen fades PES's drawing would advance |

A saved state also has `heap.txt`.

**A match of any two teams.** `pes_match STATE_DIR IMAGE PES_ROOT --home TEAM --away TEAM` lets PES take down the match the state holds, then loads
the two teams of your install and plays from the walk-out on; the numbers are PES's team numbers. `--seed N` repeats a match: without it PES's
random numbers start from the computer's clock. A state in which no match runs loads at once. Make one with
`PES_SAVE="90 DIR"` in the environment, from a state whose `start.txt` has the line `post 1 1050005` ("leave the match"); 90 is the frame after which
it is saved. What is known of the way there: [ports/pes-port-KickOff.md](ports/pes-port-KickOff.md), [ports/pes-port-AnyTeams.md](ports/pes-port-AnyTeams.md).

**What this means for other users:** you still need one capture of your own PES with a match in it, taken under Wine with sider (a PES add-on
loader) and the tools in [tools/dev/rendezvous](../tools/dev/rendezvous/README.md); the hook for the frame function is not in `hook_plan.py`'s list, `start.txt`
is written by hand, and none of this has been done on a second machine. It holds PES itself, started and with its database read; the match in it is not used.

## The frame record

`src/pes/match_frame.hpp` defines `pes::MatchFrame`, the only thing that crosses the pipe: the ball; 25 men (22 players, referee, two assistants)
with place, heading and 20 joints; fingers; PES's HUD values and popup screens; kits, names and appearance; the camera; this frame's sound events;
the stadium number; both squads and tactics; debug values. It is a plain struct written byte for byte, so program and extension must be built from the same header.

| reader | takes |
|---|---|
| `src/gdext/pes_match.*` (`PesMatch`) | starts the program, reads a frame per 1/54 s, poses the characters between the last two, places the camera |
| `src/gdext/pes_audio.*` (`PesAudio`) | the sound events |
| `src/pes/sound_rules.*`, `src/rig/joint_pose.*`, `src/pes/shown_clock.hpp` | which sound a ball touch makes, PES's joints on the character rig, the clock text |

## The Godot scene

`godot/match/pes_match.tscn` with `pes_match.gd` (which extends `match.gd`) builds players, stadium, grass, crowd and ball from your install through
the extension's `PesLibrary`, then each tick calls `PesMatch.step()` and draws. HUD and overlay: `godot/match/hud/`. Sound: `godot/match/audio/`.

Arguments after `--`: `--pes21-root DIR --pes-state DIR` (required), `--pes-image FILE` (default `$PES_EXE`), `--pes-program FILE`,
`--home TEAM --away TEAM` (left out with a state in which no match runs: the list of teams opens), `--seed N`, `--home-kit N`, `--away-kit N`, `--edit-save FILE`, `--ball ID`, `--stadium N` (PES's scene cameras stand wrong in another stadium), `--follow MAN`,
`--debug`.

The older simulation has its own extension class (`GfMatch`) and scene (`match.tscn`); neither takes part here.
