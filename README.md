# GodotFootball

PES 2021's football match, running on Linux and drawn by the Godot engine.

The match itself (players, ball, referee, team tactics, cameras) is PES's own code, translated from your copy of the game into C++ and run as a
program of its own. Godot reads each frame from that program and draws it with PES's models, textures, animations and sounds, read straight from your
PES install. No PES file is in this repository. It does hold C++ translated from PES functions (`src/pes/translated`) and reverse-engineering reports
that quote PES values (`docs/re/`).

**This is a developer build, not a game.** A match starts from memory captured in a running PES, and so far only the project's own capture setup has
made such a capture. You can build everything, but without a capture you cannot start a match yet.

## What works (23-12-26)

- One run from minute 11 of a captured match through half-time into the second half: both goals with their goal scenes and replays, the half-time
  scene, the change of ends and the kick-off. The run was ended by its frame limit at about minute 73.
- Men, joints and ball equal PES's own, bit for bit, at frames 1,420 and 9,800 of that capture.
- Drawn and played: the 22 players in their kits, the officials, ball, stadium, 3D grass and corner flags, crowd, PES's HUD and popup screens, its
  cameras, replays and wipes, ball and crowd sounds.

## What does not work yet

- **Starting a match.** Always the captured moment, teams and stadium. Kick-off from the start and a choice of teams are not done.
- Full time has not been reached. Extra time, penalties, cards, injuries and substitutions have not been run.
- Nobody can play: both sides are PES's AI; there is no pause or tactics menu.
- Where the translation still lacks a PES function, the match program stops and the scene starts the match over.
- Picture: the walk-out has none of PES's titles; shaded grass is darker than PES's and there is no ambient occlusion; the ball does not spin; faces
  do not move; players without a face pack wear a team mate's head; a black wedge shows beside the goal line.
- Sound: footsteps, chants, announcer, commentary and player voices are missing; five special-cheer sound banks do not load; the foul, offside,
  half-time and full-time whistles are connected but have not been heard.
- The translated code is correct but not readable. Only the ball's flight has been rewritten by hand (`src/pes/ball_flight`).
- Some tests of the older simulation (below) fail.

## What you need

- Linux x86_64 and a GPU with Vulkan.
- Your own PES 2021 (PC) install. The match needs the same build of `PES2021.exe` that the project's address list was made from; another is refused.
- PES running once on this machine (Wine or Proton), to dump its program image.
- CMake ≥ 3.24, Ninja, a C++20 compiler, `clang++` and `ar`, zlib, SQLite 3, Boost headers, Python 3 with `capstone`, git, curl, unzip.
  Godot 4.8 is downloaded and checksum-verified on first use (`tools/fetch_godot.sh`).

## From checkout to a running match

These steps have not been tried on a second machine or a second copy of PES.

1. `git submodule update --init`
2. Dump the image. Start PES, go to the main menu, then (the script only reads the game's memory, which needs root):

   ```bash
   sudo python3 tools/pes21_import/dump_image.py /path/to/pes_full.bin
   ```

3. Build. `PES_EXE` is that dump; `GF_DIFF_PYTHON` names a Python with `capstone` (leave it out if `python3` has it). Set `PES_EXE` before the
   first `cmake` run; later, pass `-DPES_EXE=...`.

   ```bash
   export PES_EXE=/path/to/pes_full.bin GF_DIFF_PYTHON=/path/to/python
   cmake -S . -B build -G Ninja
   cmake --build build                                                  # tools and the Godot extension
   CMAKE_BUILD_PARALLEL_LEVEL=5 cmake --build build --target pes_match  # translates about 68,000 functions; about 1 GB in build/pes_layer
   ```

4. Get a start state: a directory with the captured memory of a match. See [the start state](docs/architecture.md#the-start-state).
5. Run it (absolute paths):

   ```bash
   tools/godot.sh res://match/pes_match.tscn -- --pes21-root /path/to/PES2021 --pes-state /path/to/state --debug
   ```

   `--home TEAM --away TEAM` (PES's team numbers) makes PES load a match of two other teams of your install; without them the state's own match goes on.
   `build/apps/pes_match /path/to/state "$PES_EXE" --teams` lists the numbers.

   `F1` shows the keys with which two people give the teams' orders (coach mode), `F2` lists the teams for the next match, `Space` skips the walk-in, `F3` switches the debug overlay. The scene expects the match program at `build/apps/pes_match`; `--pes-program FILE` names another.

## Without a start state

```bash
export PES21_ROOT=/path/to/PES2021
build/apps/pesfmt_dump mounts --pes21-root "$PES21_ROOT"    # what the install holds
tools/capture_viewer.sh --face <player id> -- --team <team id>   # render one player into captures/ (needs gamescope)
```

**The older match simulation.** Before PES's own match ran here, the project simulated matches with
[GameplayFootball](https://github.com/BazkieBumpercar/GameplayFootball) (`src/sim`), with parts of PES ported into it. It is still in the tree and
still builds, but is not developed further. It needs `PES_EXE` too:

```bash
build/apps/gfsim_run --db-sql assets/fixtures/teams.sql --home 1 --away 2 --pes21-root "$PES21_ROOT"
tools/godot.sh res://match/match.tscn -- --pes21-root "$PES21_ROOT" --home-team <team id> --away-team <team id> --pes-loop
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
