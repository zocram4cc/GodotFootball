# GodotFootball

PES 2021's own football match on Linux and Windows, drawn by the Godot 4.8 engine. The computer plays both sides; you pick the teams and give them their tactics.

Players, ball, referee, team tactics and cameras are PES's own program. It is translated into C++ from your copy of the game and runs beside Godot, which draws
each moment of the match with PES's models, textures, animations and sounds, read straight from your PES folder. No PES file is in this repository; the
reports in `docs/` quote numbers and names from the game as evidence.

**This is a developer build, not a finished game.** It has been tried on one PC and with one copy of PES. It is built from a picture of the memory of your
own PES, which you take once.

## What works (29 December 2026)

- Any two teams of your PES folder, chosen in PES's own menus together with strips, stadium, ball, time of day, season, weather and match settings: from the
  walk-in to the final whistle, and then the next match. Whole matches have ended properly by day and night, in rain and snow, and with extra time and a
  penalty shoot-out.
- Your tactics: PES's game plan before the match, at half-time and when you stop play, with substitutions. Two people can also give the two teams' orders from
  the keyboard while the match runs.
- The highlights, at half-time and after the match.
- On the screen: the players in their kits with their own body shapes, the officials, the people round the pitch, ball, stadium, 3D grass, corner flags, crowd,
  PES's on-screen displays, its cameras and replays.
- Sound: the ball and the crowd.

## What does not work yet

- You cannot steer a player: both teams are the computer's.
- If the match program meets a piece of PES that has not been translated, or crashes, the match starts over.
- The menus before a match lack PES's camera button and the choice of the kick-off side.
- Picture: no fan banners and no boards on the wall round the track; pitch and track are darker and duller than in PES; puddles do not mirror; name tags are
  missing or misplaced and long names are cut off; the crowd is not dressed in blocks of the team's colours; faces do not move; a player without a face pack
  in your PES folder wears a team mate's head.
- Sound: no footsteps, chants, stadium announcer, commentary or players' voices.
- It does not yet run as smoothly as it should ([what was measured](docs/render/pes-render-Smoothness.md)).
- Much of PES's program is still machine translation that is correct but hard to read. The rules behind passing, shooting, the first touch, tackling,
  goalkeeping, the referee and the teams' shape have been rewritten by hand, in [src/pes](src/pes).

## What you need

- Linux or Windows on x86_64, a graphics card with Vulkan, and about 9 GB of free disk space.
- Your own PES 2021 (PC), running on this PC, in the version this project was made from.

Windows has only been tried under Wine, never on a real Windows PC.

The programs to install and the details are in [the install guide](docs/install.md#what-you-need).

## From checkout to a running match

[The install guide](docs/install.md) takes you from nothing to a running match on [Linux](docs/install.md#linux) or [Windows](docs/install.md#windows), even if
you have never built a program: what to type, what you should see, and [what each error message means](docs/install.md#when-something-goes-wrong). In short, you
get the source, take a picture of your running PES's memory once, build the match from it, and [start the game](docs/install.md#starting-a-match).

## Your own teams and settings

- **EDIT**: a folder with one text file for each team. Take it from a PES 2017, 2018, 2019, 2020 or 2021 save, change line-ups,
  tactics, skills and goal celebrations in any text editor, and start the game with `--edit FOLDER`: [your own teams](docs/edit.md).
- **SYSTEM**: `system.conf`, the game's settings in plain words. The game makes it on the first start:
  [system.conf](docs/system-file.md).
- **Match files**: every match you play is written to a file that plays it again, on this PC or another: [match files](docs/match-file.md).
- **Older models**: a team can wear its faces, kits, boots and gloves from PES 2014, 2015, 2016 or 2017, taken from your own copy
  of that game.

## During the match

| key | does |
|---|---|
| `Space` | skips the scene on the screen: the walk-in, a celebration, a replay, the ceremony |
| `Escape` | stops the match: statistics, sides, help, game plan, replay, camera and system settings, or back to the menus. During a scene it skips, like `Space` |
| `X` | in a replay: PES's Replay Control, the next of four cameras. The arrow keys move it, `Z` and `C` pick another player. A goal's replay then runs until you end it with `Space`. The pause's Replay always waits for `Space`, which takes you back to the pause |
| `D` | in the pause's Replay: stops and plays |
| keypad `4` and `6` | in the pause's Replay: moves slowly back and forward |
| `B` | in the pause's Replay: hides or shows PES's replay bar |
| `F1` | shows the keys for coaching both teams while the match runs |
| `F2` | opens the menus for another match |
| `F3` | shows debug information |

On a controller, `A` is Replay Control, the sticks move the camera, `LT` and `RT` pick a player, and `Start` skips or stops. In the pause's Replay, `B`
stops and plays, the d-pad and the right stick move back and forward through it, and `Back` hides the bar.

The same screens come by themselves at half-time and after the match. In the game plan, `Page Down` turns to the other team, `V` steps through a fluid
formation, `C` shows condition and stamina, and `Y` opens a player's pages. Camera, picture, sound and on-screen settings, and saved game plans, are kept in
Godot's user folder.

To start a match without the menus, add `--home` and `--away` with PES's team numbers; `build/apps/pes_match /path/to/state "$PES_EXE" --teams` lists them.

## Looking at players without a match

This needs only the plain `cmake --build build` of [the install guide](docs/install.md#5-build), not the memory picture. `gamescope` draws the pictures without
opening a window.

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
