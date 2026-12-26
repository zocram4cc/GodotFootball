# How PES's match gets to the picture

PES's program does the playing and Godot does the drawing. PES's code is translated into C++ from your copy of the game and built as a program of its own,
`pes_match`. It starts from your running PES's memory and sends each moment of the match through a pipe to Godot.

Words used here:

- **image**: a dump of `PES2021.exe` as it stands in memory while it runs. The file on disk will not do as it is: Windows fills in the addresses of its own functions when it loads the program. `PES_EXE` points at the image.
- **start state**: the memory of a PES that has started and waits in its menu before a match. PES's own start makes it here; a match starts from it.
- **VA**: an address in the image, e.g. `0x141B4F730`. PES's functions are named by it.
- **logic frame**: one step of the match, 1/54 s of play.
- **layer**: the library of PES functions translated to C++.

```mermaid
flowchart LR
  PES[PES 2021 running] -->|dump_image.py| IMG[image]
  IMG -->|make_state.py: PES's own start| STATE[start state]
  IMG -->|translator| LIB[libpestranslated.a]
  LIB --> PM[pes_match program]
  STATE --> PM
  FILES[PES install files] --> PM
  PM -->|pipe: one MatchFrame per logic frame| GD[PesMatch, GDExtension]
  FILES --> GD
  GD --> SCENE[pes_match.tscn draws it]
```

## The translator

`tools/dev/translate/` turns the x86-64 functions of the image into C++: `xlate.py` writes one function, instruction by instruction (`capstone` decodes);
`pdata.py` finds where functions begin and end; `gen_dispatch.py` writes the table that leads from a VA to its C++ function, for indirect calls.

A translated function is `void pes_fn_<VA>(PesState& s)`. `PesState` holds the CPU's registers, and memory is read and written at the same addresses PES
used. Calls into Windows and the C runtime are replaced by small models (`import_stubs.json`, `stubs.json`, and those in `apps/`). The image's constants are
written into the C++, so the generated code stays in your build folder.

What that code needs from its surroundings, such as PES's memory heap, is in `src/pes/translated`.

## The layer

`tools/dev/translate/layer_addresses.txt` lists every function a frame of a PES match needs, about 76,000. Its first line is a hash of the image the
addresses belong to; another image is refused.

`tools/build_pes_layer.sh --exe "$PES_EXE" --out DIR [--jobs N]` translates every listed function, compiles the C++ with `clang++` and packs it into
`DIR/libpestranslated.a`. CMake runs it before `pes_match` when `PES_EXE` is set; `-DGF_PES_FRAME_LAYER=FILE` links a library that is already made instead.
Details, sizes and times: [ports/pes-port-LayerBuild.md](ports/pes-port-LayerBuild.md).

Some of those functions have been rewritten by hand and take the translated ones' place; they are in the folders of `src/pes` that have a README
([developing.md](developing.md) says how that works).

## The match program: `apps/pes_match*.cpp`

```
pes_match STATE_DIR IMAGE [PES_ROOT]
```

It maps the captured memory and the image at the addresses they had in the game, which is why it is a program of its own: inside Godot, some library might
already sit there. No page of PES's memory is executable, so every instruction that runs is the program's own. For each logic frame it:

1. runs PES's frame (players, referee, ball, team AI, match rules, cameras) in the translated C++, on one thread;
2. serves the files PES asks for, such as goal scenes, from your install; this needs `PES_ROOT`;
3. gives the answers PES's menus would give where no menu is shown: the game plan and "ready" before a restart, and "continue" at half-time. A match
   started from PES's menus in Godot waits at half-time for you; otherwise it goes on by itself after 600 logic frames;
4. reads what there is to draw and hear out of PES's memory and writes one `pes::MatchFrame` to its standard output.

The two coaches' orders come in on its standard input, a line each ([ports/pes-port-CoachMode.md](ports/pes-port-CoachMode.md)).

The pipe is the clock: the program computes ahead only as far as the reader lets it, and ends when the reader closes the pipe.

**Saving.** With `PES_SAVE="FRAME DIR"` in the environment it writes its memory after logic frame `FRAME` into `DIR`, and that folder is a start state
again. 600 frames played after loading equalled the unbroken run.

### The start state

`STATE_DIR` holds:

| file | holds |
|---|---|
| `mem.bin` | the memory of a running PES, taken as it was about to run one frame (function `0x141B4F730`) |
| `native_ctx.bin`, `native_maps.txt` | the registers at that moment, and the list of memory pages |
| `start.txt` | lines `set ADDRESS VALUE` and `at FRAME ADDRESS VALUE` for values the memory picture lacks; empty for a state taken in the main menu |

`tools/pes21_import/take_state.py` writes all four. A state saved by `pes_match` also has `heap.txt`, and `sounds.txt` with the sounds that are playing; one
saved before PES's sound ran in this program lacks it, and its match is silent.

**Any two teams.** `pes_match STATE_DIR IMAGE PES_ROOT --home TEAM --away TEAM` lets PES end the match the state holds, then loads the two teams of
your install and plays from the walk-out on. The numbers are PES's team numbers. `--seed N` repeats a match; without it PES's random numbers start from the
computer's clock. A state taken in the main menu holds no match, so it loads the teams at once. You can also make such a state from one with a match in it:
run with `PES_SAVE="90 DIR"` from a state whose `start.txt` has the line `post 1 1050005` ("leave the match"). What is known of the way a match is loaded:
[ports/pes-port-KickOff.md](ports/pes-port-KickOff.md), [ports/pes-port-AnyTeams.md](ports/pes-port-AnyTeams.md).

### What a match needs from your PES

| what | from | may be shared |
|---|---|---|
| the PES 2021 folder: `Data/*.cpk`, and `download/` if there | your own install; only read | no |
| the image (`pes_full.bin`) | your running PES, once: `sudo python3 tools/pes21_import/dump_image.py IMAGE` | no |
| the start state | PES's own start, run by `tools/pes21_import/make_state.py PES_ROOT IMAGE STATE_DIR`; the Godot scene calls it | no |
| `build/apps/pes_match` | built here from your image | no: it is PES's code, translated |

PES does not need to run any more. The image must be of the same version of PES as the project's list of functions. With a state from the main menu,
`--home` and `--away` are required, as no match is in it (the Godot scene opens PES's menus instead).

## The frame record

`src/pes/match_frame.hpp` defines `pes::MatchFrame`, the only thing that crosses the pipe: the ball; 25 men (22 players, the referee and two assistants)
with place, heading and 20 joints; fingers; PES's on-screen values and popup screens; kits, names and appearance; the camera; the sounds PES started, changed
and stopped; the stadium number; both squads and their tactics; debug values. It is a plain structure written byte for byte, so program and extension must be
built from the same header.

| reader | takes |
|---|---|
| `src/gdext/pes_match.*` (`PesMatch`) | starts the program, reads a frame every 1/54 s, poses the players between the last two, places the camera |
| `src/gdext/pes_audio.*`, `pes_sound_stream.*` (`PesAudio`) | PES's sounds by their handles, and its open sound sheets; the waves are decoded from your install while they play |
| `src/pes/sound_places.*`, `src/rig/joint_pose.*`, `src/pes/shown_clock.hpp` | where a sound is heard, PES's joints on the character skeleton, the clock text |

## The Godot scene

`godot/match/pes_match.tscn` with `pes_match.gd` builds players, stadium, grass, crowd and ball from your install through the extension's `PesLibrary`; then
each tick it calls `PesMatch.step()` and draws. The on-screen display and menus are in `godot/match/hud/`, sound in `godot/match/audio/`.

Arguments after `--`:

| argument | means |
|---|---|
| `--pes21-root DIR` | your PES folder (required) |
| `--pes-state DIR` | the start state; default `$PES_STATE`, else the scene makes one in Godot's user folder |
| `--pes-image FILE` | the image; default `$PES_EXE` |
| `--pes-program FILE` | another match program than `build/apps/pes_match` |
| `--home TEAM --away TEAM` | two teams without the menus |
| `--seed N` | the same match again |
| `--minutes N`, `--extra-time 0\|1`, `--shoot-out 0\|1` | the match's length and what follows a draw |
| `--stadium N`, `--ball N`, `--night 0\|1`, `--weather 0\|1\|2`, `--season 0\|1`, `--home-kit N`, `--away-kit N` | the match's settings; `MATCH_OPTIONS` in `pes_match.gd` lists all |
| `--edit-save FILE` | your EDIT save, for how players look |
| `--follow MAN` | the camera follows one of the 25 men (0 to 24) |
| `--debug` | debug overlay from the start |
