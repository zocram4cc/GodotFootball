# Match files

The game writes every match you play into a file. With that file you can watch the same match again, on this PC or on another one.

## Where the files are

In the folder `matches` of the game's user folder, next to `system.conf`:

- Linux: `$HOME/.local/share/godot/app_userdata/GodotFootball/matches`
- Windows: `%APPDATA%\Godot\app_userdata\GodotFootball\matches`

A file is named after the time its match began, such as `match-20261230-181502.match`. The game keeps the newest 20 and deletes older ones.
It only deletes files it named itself: rename a file to keep it for good.

A match you leave half-way, or that a crash cuts off, has a file too. It repeats up to where the match stopped; from there you play on.

## Play a match again

Start the game as usual and add `--repeat` with the file, its place given in full:

```bash
tools/godot.sh res://match/pes_match.tscn -- --pes21-root "/path/to/PES 2021" --repeat "$HOME/derby.match"
```

The match runs by itself. What you press does not change it; skipping, too, happens where it happened the first time. After the match you go on as usual.
Should it turn out not to be the same match, your buttons work again from then on, so that no break waits for ever.

Without the game's window, the match program does the same: `pes_match STATE_FOLDER PES_IMAGE PES_FOLDER --repeat FILE`. `STATE_FOLDER` is
`pes_start` in the game's user folder.

At the end of the recorded match, one line in the terminal says whether it was the same one:

```
pes_match: the same match as recorded, 2-1
pes_match: not the same match: the score is 1-0, 2-1 was recorded; the ball and the men are elsewhere from frame 6000 on
```

To tell, the game compares the score, and, about once a minute of play, where the ball and everyone on the pitch are.

## On another PC

That PC needs:

- the same PES 2021, with the same mods and packs;
- the program image (`pes_full.bin`) of that same PES;
- GodotFootball, set up as in [install.md](install.md);
- PES 2021 started there once, so that its settings are in `Documents/KONAMI`;
- the match file.

Your teams and saves are not needed: both teams are in the file. Without your saves, the colours of the fans' banners may differ; the
play is the same.

## What decides a match

The file holds or checks all of this:

| | what | if the other PC differs |
|---|---|---|
| image | the PES program image | the game refuses |
| start | PES's own start, or a saved state | the game refuses another kind of state, or another saved state |
| teams | both teams in full: players, abilities, skills, tactics | the file's teams play |
| settings | minutes, stadium, weather, level and the rest, as the match really used them | the file's are used |
| seed | the number PES's random numbers start from | the file's is used |
| officials | the referee and his assistants | the file's are used |
| orders | every skip, substitution, tactic, replay button and so on, with the frame it came in | the file's are given |
| program | the version of GodotFootball | the game says so and plays |
| system | Linux or Windows, and on Linux the C library: their sines differ in the last digit ([windows.md](windows.md)) | the game says so and plays |

When the program or the system differ, the match may part from the recorded one; the last line says whether it did.

## What the file looks like

It is a plain text file. A shortened one:

```
version  v1alpha1
kind     match
# A match played in GodotFootball. Start the game with --repeat and this file to watch it again (docs/match-file.md).

match
  program               045d854
  system                linux glibc 2.44
  image                 0e52bdf697b4e067
  start                 pes 647 968e1
  seed                  7
  officials             1 10 23
settings
  minutes               3
  stadium               29

home  install
team 701 "Home United" short "HOM" pes 2021
...

away  file
team 702 "Away City" short "AWY" pes 2021
...

orders
  648     breaks wait
  1247    skip
  2059    1 tactic 1
  2815    1 change 9 18
  3000    check d1b636ff9c159ced
  28977   end 0-1 7b58c4cc559468ea
```

`start pes` means PES's own start, with the frame and clock it was at. `install` means the team is the install's own; `file` means a
[team file or your EDIT folder](edit.md) gave it. Each team is written as a [team file](edit.md#the-team-file).

Under `orders`, `check` lines hold where the ball and the men were, and `end` holds the score and the same at the last frame.

You may edit a team in the file, such as one ability, to see what changes. The match then plays with your team, and the last line usually
says it is not the same match.

## A later match of one run

The match program can play several matches in one run, ordered one after the other. Only the first of them is sure to repeat, and the file
of a later one says so. The game starts the program anew for every match, so its files have no such note.
