# GodotFootball

PES 2021's football match, running on Linux and drawn by the Godot engine.

The match itself (players, ball, referee, team tactics, cameras) is PES's own code, translated from your copy of the game into C++ and run as a
program of its own. Godot reads each frame from that program and draws it with PES's models, textures, animations and sounds, read straight from your
PES install. No PES file is in this repository. It does hold reverse-engineering reports
that quote PES values (`docs/re/`).

**This is a developer build, not a game.** A match starts from memory taken once from your own running PES, in its main menu. None of this has been
tried on a second machine yet.

## What works (23-12-26)

- One run from minute 11 of a captured match through half-time into the second half: both goals with their goal scenes and replays, the half-time
  scene, the change of ends and the kick-off. The run was ended by its frame limit at about minute 73.
- Any two teams of your install, chosen in PES's own menus, from the walk-in to the final whistle, and the next match after it.
- Men, joints and ball equal PES's own, bit for bit, at frames 1,420 and 9,800 of that capture.
- Drawn and played: the 22 players in their kits, the officials, ball, stadium, 3D grass and corner flags, crowd, PES's HUD and popup screens, its
  cameras, replays and wipes, ball and crowd sounds.

## What does not work yet

- Nobody can play: both sides are PES's AI; there is no pause or tactics menu.
- Where the translation still lacks a PES function, the match program stops and the scene starts the match over.
- Picture: the walk-out has none of PES's titles; shaded grass is darker than PES's and there is no ambient occlusion; the ball does not spin; faces
  do not move; players without a face pack wear a team mate's head; a black wedge shows beside the goal line.
- Sound: footsteps, chants, announcer, commentary and player voices are missing; five special-cheer sound banks do not load; the foul, offside,
  half-time and full-time whistles are connected but have not been heard.
- The translated code is correct but not readable. Only the ball's flight has been rewritten by hand (`src/pes/ball_flight`).

## What you need

- Linux x86_64 and a GPU with Vulkan.
- Your own PES 2021 (PC) install. The match needs the same build of `PES2021.exe` that the project's address list was made from; another is refused.
- PES running once on this machine (Wine or Proton), to dump its program image.
- CMake ≥ 3.24, Ninja, a C++20 compiler, `clang++` and `ar`, zlib, Python 3 (with `venv`), git, curl, unzip, and the network while building.
  Tried with GCC 16, clang 23, Python 3.14. `gamescope` only for `tools/capture_viewer.sh`.
- Building with 4 jobs took 19 minutes on a Ryzen 7 5800X3D (8 for the tools, 11 for PES's code), at most 2.5 GB of memory and 3.4 GB of disk; image and state
  add 1.1 GB, Godot 0.4 GB.
  Godot 4.8 is downloaded and checksum-verified on first use (`tools/fetch_godot.sh`).

## From checkout to a running match

Tried from a fresh clone with an empty home directory on 25-12-26, but not on a second machine or with a second copy of PES.

1. Get the source. The branch matters: `main` is an older project.

   ```bash
   git clone -b OpeningWhistle https://github.com/zocram4cc/GodotFootball.git
   cd GodotFootball
   git submodule update --init
   ```

2. Start PES and go to its main menu. Take both of these there, once; the scripts only read the game's memory, which needs root. PES goes on afterwards
   and is not needed again.

   ```bash
   sudo python3 tools/pes21_import/dump_image.py /path/to/pes_full.bin                     # the program image
   sudo python3 tools/pes21_import/take_state.py /path/to/state /path/to/pes_full.bin      # the start state, about 700 MB
   ```

   What the state holds: [the start state](docs/architecture.md#the-start-state).

3. A Python with `capstone`, for the translator:

   ```bash
   python3 -m venv /path/to/venv
   /path/to/venv/bin/pip install capstone
   ```

4. Build. Set both variables before the first `cmake` run and in every shell you build or play from; `PES_EXE` is the image, not `PES2021.exe`.

   ```bash
   export PES_EXE=/path/to/pes_full.bin GF_DIFF_PYTHON=/path/to/venv/bin/python
   cmake -S . -B build -G Ninja
   cmake --build build                                                  # tools and the Godot extension
   CMAKE_BUILD_PARALLEL_LEVEL=4 cmake --build build --target pes_match  # translates about 76,000 functions; interrupted, it goes on where it was
   ```

5. Run it (absolute paths):

   ```bash
   tools/godot.sh res://match/pes_match.tscn -- --pes21-root /path/to/PES2021 --pes-state /path/to/state --debug
   ```

   With a state that holds no match PES's own menus open: teams, strips, stadium, ball, time, season and weather, match settings. Arrow keys, `Enter`, `Escape`, `R` for a random
   team, or the mouse. After the match they are back. With `PES_STATE=/path/to/state` set as well, `tools/godot.sh -- --pes21-root /path/to/PES2021` is enough.

   `--home TEAM --away TEAM` (PES's team numbers) starts a match of two teams without the menus; with a state that holds a match, that one goes on without them.
   `build/apps/pes_match /path/to/state "$PES_EXE" --teams` lists the numbers.

   `Escape` stops the match: PES's game plan, statistics, the course of the match (`Page Down`), system settings, back to the menus. At half-time and after
   the match the same screens come by themselves. In the game plan, which the match menu has too, `Page Down` turns to the other team, `V` through a fluid
   formation, `C` to condition and stamina, `Y` opens a man's four pages. The settings (camera, picture, sound, what the screen shows) and saved game plans are
   kept in Godot's user folder.

   `F1` shows the keys with which two people give the teams' orders (coach mode), `F2` opens the menus for another match, `Space` skips the walk-in, `F3` switches the debug overlay. The scene expects the match program at `build/apps/pes_match`; `--pes-program FILE` names another.

## Without a start state

```bash
export PES21_ROOT=/path/to/PES2021
build/apps/pesfmt_dump mounts --pes21-root "$PES21_ROOT"    # what the install holds
tools/capture_viewer.sh --face <player id> -- --team <team id>   # render one player into captures/ (needs gamescope)
```

## How the install is read

The install folder is given at run time (`PES21_ROOT` for the command-line tools and tests, `--pes21-root DIR` for the tools and Godot scenes) and
is never written to the repository. Archives are read in the order the game uses them: `Data/`, then `download/` in `DpFileList.bin` order, then
sider's live-cpk folders from `sider.ini`. Later sources override earlier ones.

With your EDIT save (`EDIT00000000` in PES's `save` folder; read, never written) players wear what your game shows them in:

```bash
tools/capture_viewer.sh --face <player id> -- --team <team id> --kit 0 --edit-save /path/to/EDIT00000000
```

Without it they use `PlayerAppearance.bin`, as the game does. Tests read the save from `PES21_EDIT_SAVE` and skip those checks when it is unset.

## Read on

| page | for |
|---|---|
| [docs/architecture.md](docs/architecture.md) | how PES's match gets from your executable to the picture |
| [docs/developing.md](docs/developing.md) | changing code: where things live, replacing PES functions, finding why a match stops, tests |
| [docs/README.md](docs/README.md) | all documentation: port reports, reverse-engineering reports, plans |

## Licence

AGPL-3.0-only. See `NOTICE` for attributions.
