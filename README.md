# GodotFootball

PES 2021's own football match on Linux, drawn by the Godot 4.8 engine. The computer plays both sides; you pick the teams and give them their tactics.

Players, ball, referee, team tactics and cameras are PES's own program. It is translated into C++ from your copy of the game and runs beside Godot, which draws
each moment of the match with PES's models, textures, animations and sounds, read straight from your PES folder. No PES file is in this repository; the
reports in `docs/` quote numbers and names from the game as evidence.

**This is a developer build, not a finished game.** It has been tried on one PC and with one copy of PES. A match starts from two pictures of the memory of
your own PES, which you take once.

## What works (25 December 2026)

- Any two teams of your PES folder, chosen in PES's own menus together with strips, stadium, ball, time of day, season, weather and match settings: from the
  walk-in to the final whistle, and then the next match. Whole matches have ended properly by day and night, in rain and snow, and with extra time and a
  penalty shoot-out. The newest changes, from the evening of 25 December, have not yet been through a whole match.
- Your tactics: PES's game plan before the match, at half-time and when you stop play, with substitutions. Two people can also give the two teams' orders from
  the keyboard while the match runs.
- On the screen: the players in their kits with their own body shapes, the officials, the people round the pitch, ball, stadium, 3D grass, corner flags, crowd,
  PES's on-screen displays, its cameras and replays.
- Sound: the ball and the crowd.

## What does not work yet

- You cannot steer a player: both teams are the computer's.
- If the match program meets a piece of PES that has not been translated, or crashes, the match starts over.
- The game plan lacks some of PES's pages, among them Auto Lineup Select and player ratings, and no highlights play at half-time.
- Picture: no fan banners and no boards on the wall round the track; pitch and track are darker and duller than in PES; puddles do not mirror; name tags are
  missing or misplaced and long names are cut off; the crowd is not dressed in blocks of the team's colours; faces do not move; a player without a face pack
  in your PES folder wears a team mate's head.
- Sound: no footsteps, chants, stadium announcer, commentary or players' voices.
- It does not yet run as smoothly as it should ([what was measured](docs/render/pes-render-Smoothness.md)).
- Much of PES's program is still machine translation that is correct but hard to read. The rules behind passing, shooting, the first touch, tackling,
  goalkeeping, the referee and the teams' shape have been rewritten by hand, in [src/pes](src/pes).

## What you need

- Linux on x86_64 and a graphics card with Vulkan.
- Your own PES 2021 (PC). Its `PES2021.exe` must be the same version as the one this project was made from; another is refused.
- PES running once on this PC, under Wine or Proton, so that the two memory pictures can be taken. Taking them needs `sudo`:
  - the **program image**: PES's program as it stands in memory once it has unpacked itself (the file on disk is packed);
  - the **start state**: the memory of PES waiting in its main menu, with everything it set up while it started. A match starts from it.
- CMake 3.24 or newer, Ninja, a C++20 compiler, `clang++` and `ar`, zlib, Python 3 with `venv`, git, curl, unzip, and a network connection while building.
  Tried with GCC 16, clang 23 and Python 3.14.
- With four jobs the build took 19 minutes on a Ryzen 7 5800X3D, at most 2.5 GB of memory and 3.4 GB of disk. The two pictures add 1.1 GB and Godot 0.4 GB.
  Godot 4.8 is downloaded and checked on first use.

## From checkout to a running match

1. Get the source:

   ```bash
   git clone https://github.com/zocram4cc/GodotFootball.git
   cd GodotFootball
   git submodule update --init
   ```

2. Start PES, go to its main menu and take both pictures there. The scripts only read the game's memory, and PES carries on afterwards; you do not need it again.

   ```bash
   sudo python3 tools/pes21_import/dump_image.py /path/to/pes_full.bin                  # the program image
   sudo python3 tools/pes21_import/take_state.py /path/to/state /path/to/pes_full.bin   # the start state
   ```

   `/path/to/state` is a folder that does not exist yet.

3. Make a Python environment with `capstone`, which the translator needs:

   ```bash
   python3 -m venv /path/to/venv
   /path/to/venv/bin/pip install capstone
   ```

4. Build. Set both variables before the first `cmake` run and in every shell you build or play from. `PES_EXE` is the program image, not `PES2021.exe`.

   ```bash
   export PES_EXE=/path/to/pes_full.bin GF_DIFF_PYTHON=/path/to/venv/bin/python
   cmake -S . -B build -G Ninja
   cmake --build build                                                    # tools and the Godot extension
   CMAKE_BUILD_PARALLEL_LEVEL=4 cmake --build build --target pes_match    # translates PES's match, about 76,000 functions
   ```

   If the last step is interrupted, run it again: it goes on where it was.

5. Play, with full paths:

   ```bash
   tools/godot.sh res://match/pes_match.tscn -- --pes21-root /path/to/PES2021 --pes-state /path/to/state
   ```

   PES's own menus open. Choose the teams and the rest with the arrow keys, `Enter` and `Escape` (or the mouse; `R` picks a random team), then Kick Off.
   After the match the menus come back.

## During the match

| key | does |
|---|---|
| `Space` | skips the walk-in |
| `Escape` | stops the match: game plan, statistics, the course of the match, system settings, or back to the menus |
| `F1` | shows the keys for coaching both teams while the match runs |
| `F2` | opens the menus for another match |
| `F3` | shows debug information |

The same screens come by themselves at half-time and after the match. In the game plan, `Page Down` turns to the other team, `V` steps through a fluid
formation, `C` shows condition and stamina, and `Y` opens a player's pages. Camera, picture, sound and on-screen settings, and saved game plans, are kept in
Godot's user folder.

To start a match without the menus, add `--home` and `--away` with PES's team numbers; `build/apps/pes_match /path/to/state "$PES_EXE" --teams` lists them.

## Looking at players without a match

This needs only the plain `cmake --build build` of step 4, not the memory pictures. `gamescope` draws the pictures without opening a window.

```bash
export PES21_ROOT=/path/to/PES2021
build/apps/pesfmt_dump mounts --pes21-root "$PES21_ROOT"          # what the install holds
tools/capture_viewer.sh --face <player id> -- --team <team id>     # pictures of one player, into captures/
```

With `--edit-save /path/to/EDIT00000000` after `--`, the player wears what your game shows him in (the save is in PES's `save` folder and is only read).

## Your PES folder and mods

The folder is only read, never written. PES's own archives in `Data/` and `download/` are read as the game orders them. Files that sider would add on top are
not used unless a tool is asked to (`pesfmt_dump --sider`, `tools/dt18_atlas.py --sider`).

## Read on

| page | what it tells you |
|---|---|
| [docs/README.md](docs/README.md) | all documentation, and where to find how PES does a thing |
| [docs/re/README.md](docs/re/README.md) | how PES decides, passes, shoots, tackles, referees, animates and draws |
| [docs/architecture.md](docs/architecture.md) | how PES's match gets from your copy of the game to the picture |
| [docs/developing.md](docs/developing.md) | changing the code |

## Licence

AGPL-3.0-only. See `NOTICE` for attributions.
