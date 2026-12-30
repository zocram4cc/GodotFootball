# EDIT: your own teams

An **EDIT** is a folder of plain text files, one for each team: its squad, players and tactics. You change a team in any
text editor, and it plays in a match in place of the team of the same number. Your PES saves are only read.

```text
my-edit/
  teams/702-a.team      one file for each team
  teams/711-cgl.team
  system.conf           the game's settings (the game makes it)
```

- [Change a line-up](#change-a-line-up), if you already have the folder
- [Get the folder from a save](#get-the-folder-from-a-save)
- [Play with it](#play-with-it)
- [The team file](#the-team-file), every part of it
- [Skills](#skills) and [goal celebrations](#goal-celebrations)
- [SYSTEM: the game's settings](#system-the-games-settings)

## Change a line-up

Open the team's file in `teams/`. Under `players`, **the first eleven lines start and the rest are the bench, in this
order**. To swap two players, swap their lines, save the file and start a match.

The first line of the list plays where line 1 of each formation stands, the second where line 2 stands, and so on. The
names behind `#` beside a formation are not read, so they may be out of date after a swap. Captain, takers and
instructions are given by shirt number, so they stay with their player.

To check a file before a match, type this in the game's folder:

```sh
build/apps/pes_teams --check "$HOME/my-edit/teams/702-a.team"
```

It says `fine`, or names the line that is wrong.

## Get the folder from a save

First the game must be installed as [the install guide](install.md) says. The save is the file `EDIT00000000` in the PES
game's `save` folder under `Documents/KONAMI`. Saves of PES 2017, 2018, 2019, 2020 and 2021 can be read.

Type these commands in the game's folder, with your own paths. They are for Linux:

```sh
build/apps/pes_teams --export "/path/to/EDIT00000000" "$HOME/my-edit"     # every team of the save
build/apps/pes_teams "/path/to/EDIT00000000"                              # the teams in it, with their numbers
build/apps/pes_teams "/path/to/EDIT00000000" 702 "$HOME/702.team"         # one team only
```

The export writes nothing when one of the teams is in the folder already, so that it does not undo your changes.
`--force` at the end writes over those files.

## Play with it

Start the game as in [Starting a match](install.md#starting-a-match), with `--edit` and your folder behind it:

```sh
tools/godot.sh res://match/pes_match.tscn -- --pes21-root "/path/to/PES 2021" --edit "$HOME/my-edit"
```

Or write the folder once into the `system.conf` of the game's user folder, under `paths`, as `edit folder`; then you do
not need `--edit`.

Each side's team comes from your folder when it has it, else from the installed PES 2021. A team file with no players
is ignored, and the installed team plays. The menus still list the installed game's teams and names, so pick the
installed team that your file takes the place of.

To play one file without a folder, use `--home-file FILE` or `--away-file FILE`. Such a file takes priority over the folder.

**A number at the start of a file's name** must be the number of the team inside; the rest of the name is for you. A
second file with the same team is refused. The game never writes your team files.

**Models of older games.** A team's line `models pes 2017` says from which game its faces, kits, boots and gloves come. PES
2014, 2015, 2016, 2017 and 2021 work. For the older four, write that game's folder into `system.conf` under `paths`, as
`pes14`, `pes15`, `pes16` or `pes17`. Without a folder, and for PES 2018 to 2020, the team is drawn from PES 2021.

For one start, `--home-looks FOLDER` and `--away-looks FOLDER` give one side's folder, whatever the team file says.

## The team file

`#` starts a comment. The parts of a file come in this order.

```text
version  v1alpha1
kind     team
```

Every file begins with these two lines. The format may still change; the version says which one a file is written in,
and a file of another version or kind is refused.

```text
team 711 "Example FC" short "EXF" pes 2019
```

The team's number, name and short name. `pes 2019` says which game it came from. A file may hold several teams, each
beginning with its `team` line.

```text
models pes 2017
```

The game whose faces, kits, boots and gloves the team wears ([which ones work](#play-with-it)). A team taken out of a
save names the save's game; change it if your models are in another.

```text
players
# all 77: every ability 77. One that differs stands behind it: all 77 but spd 80, fin 99
  9   70009  "Some Name"  "NAME"  CF  24 180  75 right 2 3 4 1  all 77 but spd 80
  1   70001  "Keeper"     "K"     GK  31 190  84 left  1 1 4 2  all 77
```

One line for each player, with these in order:

- shirt number, player id, name, name on the shirt
- position, age, height in cm, weight in kg
- stronger foot, weak foot use and accuracy (1 to 4), form (1 to 8), injury resistance (1 to 3)
- abilities (40 to 99)

**The first eleven lines start, the rest are the bench, in this order.**

The abilities are `all 77`, with the ones that differ behind `but`. A player with many different ones has a row of 25
numbers instead. Their short names:

| | | | | |
|---|---|---|---|---|
| `off` offensive awareness | `ctl` ball control | `dri` dribbling | `tig` tight possession | `low` low pass |
| `lof` lofted pass | `fin` finishing | `hea` heading | `plk` place kicking | `cur` curl |
| `spd` speed | `acc` acceleration | `kpw` kicking power | `jmp` jump | `phy` physical contact |
| `bal` balance | `sta` stamina | `def` defensive awareness | `win` ball winning | `agg` aggression |
| `gk` goalkeeper awareness | `cat` catching | `clr` clearing | `rfl` reflexes | `rch` reach |

A `-` stands for an ability the player's game does not have ([older games](#what-older-games-lack)).

```text
skills
  9  "Some Name"  Goal Poacher | Heading, First-time Shot | com Trickster | also SS A, RWF B
  1  "Keeper"     - | GK Long Throw
```

A line holds, in this order:

- the player's number and name (the name is only for you to read)
- his playing style (`-` for none) and his skills
- if he has any: the computer's playing styles (`com`), the other positions he can play (`also`, with `A` or `B`) and his
  goal celebrations (`celebration 12, 163`)

His own position is always an `A`.

A playing style works only in the positions PES allows it in, so a centre-back with `Goal Poacher` plays as if he had none.
To make every style work everywhere, switch on `Playing Styles : All Positions` in the game's match settings, or set
`all playing styles  on` under `match` in [`system.conf`](system-file.md).

See [Skills](#skills) and [goal celebrations](#goal-celebrations) below.

```text
looks
  9  skin 2  boots 55   gloves 11   sleeves 2  inners 0  socks 1  untucked no
```

What he wears, by the game's own numbers. Skin 7 is the invisible skin that the 4chan Cup's full player
customisation pack adds to PES; without that pack there is no skin 7.

```text
rest
  9 312 4:ab01 84:504c414345
```

The parts of a player's record that we have no names for yet, such as his motions and the face editor's settings. They are
kept so that nothing from your save is lost; leave these lines as they are. Each gives the size of the record, then the
place and the bytes, in hex, of every part that is not zero.

```text
preset 1
  attacking style     Possession Game          # or Counter Attack
  build up            Short-pass               # or Long-pass
  attacking area      Wide                     # or Centre
  positioning         Flexible                 # or Maintain Formation
  defensive style     Frontline Pressure       # or All-out Defence
  containment area    Centre                   # or Wide
  pressuring          Aggressive               # or Conservative
  support range       4                        # 1 to 10
  defensive line      7                        # 1 to 10
  compactness         5                        # 1 to 10
  numbers in attack   many                     # few, medium or many
  numbers in defence  medium
  fluid formation     on                       # the team changes shape with the ball
  attack 1            Tiki-Taka
  attack 2            Defensive 6              # shirt number of the player it is for
  defence 1           Gegenpress
  defence 2           Counter Target 9
  formation   kick-off          in possession     = kick-off
    1         GK   52   3       GK   52   3
    2         CB   63  10       CB   63  12
    ...                                          # eleven lines, one for each player who starts
preset 2 = preset 1
```

Three presets; a match starts with the first. The formation has three columns: kick-off, in possession and out of
possession. Each cell is a position, then x from the left touchline (0) to the right (104), then y from your goal line
towards theirs (up to 52). Line 1 is the first player in the list, line 2 the second, and so on. A formation that
is the same as one to its left is not written again: its head says `= kick-off` or `= in possession`. A preset that is
the same as an earlier one is one line, `preset 2 = preset 1`.

PES keeps line 1 in goal and wants one goalkeeper, two to five defenders, one to six midfielders and one to five forwards, so a match changes
positions until your formation fits. To have it played as you write it, switch on `Formations : Freehand` in the match settings, or set
`freehand formations  on` under `match` in [`system.conf`](system-file.md). Any line then takes any position and any spot: ten centre-forwards,
no goalkeeper, or all eleven on one spot.

You can set such a formation in the game plan too. With the setting on, hold Enter (the pad's A) on a player on the team sheet, or drag him with the
mouse. Move him with the arrows, change his position with Y (the pad's X) or the mouse wheel, and press Enter to keep it.

The advanced instructions are:

- in attack: `off`, Hug the Touchline, False No. 9, False Full Backs, Attacking Full Backs, Wing Rotation, Tiki-Taka,
  Centring Targets, False Winger, Defensive, Anchoring
- in defence: `off`, Swarm the Box, Deep Defensive Line, Gegenpress, Tight Marking, Counter Target, Wing Back

Defensive, Anchoring and Counter Target are for one of your players: write his shirt number behind them. Tight Marking is
about an opponent, and its number is PES's own for him, not a shirt number. Leave it as your save had it, or write `-` for
nobody.

```text
set pieces   long free kick 9, short free kick 9, 2nd taker 1, left corner 9, right corner 9
             penalty 9, captain 1, join attack 4 5 -
auto         substitutions off, offside trap off, change preset tactics off
             change attack/defence level off, switch preset tactics off, lineup select off
```

`join attack` is the three players who go forward for set pieces.

## Naming a player

Where the file asks for a player, write his shirt number. If two wear the same number, write `@` and his place in the
`players` list instead: `@3` is the third. `-` is nobody.

## Words and numbers

Capitals do not matter. The names of settings, skills, playing styles and instructions are the ones PES 2021's English
menu uses. A value without a name stands as a number, and the file keeps it as it is.

## Mistakes in a file

A word or a line this version does not know is skipped, and you are told its line number. So is a misspelled skill: the
message gives the nearest name. A value that cannot be read, such as a slider of 19 or an unknown position, is refused:
the file is not used. A match then starts only if both its teams are in files that can be read.

## What older games lack

A team keeps only what its game had. Nothing is filled in from a later game.

PES 2017 to 2019 have no tight possession and no aggression, but a match needs both. A player whose other abilities are
all the same number gets that number for the two. Any other player gets his dribbling as tight possession and his ball
winning as aggression. To choose them yourself, write them into the file: `all 77 but tig 80, agg 70`, or in their
columns in a row of numbers.

**PES 2017** has none of these:

- abilities: tight possession, aggression
- skills: Double Touch, Cross Over Turn, Step On Ball Control, Chip Shot Control, Dipping Shot, Rising Shots, No Look
  Pass, GK High Punt, Penalty Specialist, GK Penalty Saver, Interception, Long Range Shooting, Through Passing
- playing styles: Roaming Flank, Cross Specialist, Orchestrator, Full-back Finisher
- advanced instructions: Defensive, False Winger, Anchoring, Wing Back
- Switch Preset Tactics

**PES 2018** lacks the same, but has Defensive, False Winger and Wing Back.

**PES 2019** has none of these: tight possession, aggression, the skills Long Range Shooting and Through Passing, the
advanced instruction Anchoring.

**PES 2020** has all that PES 2021 has.

A team file holds no kits, colours, manager or stadium. In a match those come from the installed game. A player's
motions and face settings are in `rest`.

## Skills

A player's skills stand on his line in the `skills` list, with commas between them. To give him one, write its name there:

```text
skills
  9  "Some Name"  Goal Poacher | Heading, Lurker, Curl Master
```

Our 23 extra skills go in the same list: All Out, Sweeper Keeper, Feint Artist, Lurker, Storming Full Back, Thunder Free Kick, Joga Bonito, Step Master, Cut-in Touch, Curl Master, Show Fall,
Sole Trap, Roulette Touch, Chapeau Touch, Sombrero Touch, Turning Lean, Raw Strike, Box Crosser, Eighth Move, Switch
Turn, Nedved Drive, Outside Touch and Robben Drive. [What each does, and whether you will see it](../src/pes/player_skills/README.md).

`Star`, written in the same list, makes the crowd greet him as it does PES's stars. In PES this happens only before a
penalty shoot-out: it picks the first taker who is a star or a very good finisher.

## Goal celebrations

A player has up to two. Write them at the end of his `skills` line:

```text
  9  "Some Name"  Goal Poacher | Heading | celebration 12, 163
```

`1` to `162` are the celebrations PES's editor offers, `-` is none. From `163` on come the 35 celebrations PES keeps for
single players; with these numbers any player can have them. If a player is given two from 163 on, only the first counts.

PES does not show a player's celebration after every goal. There is no button for it: in Coach Mode the computer chooses, and one from 163 on usually comes after one goal in four, or fewer.

The middle column is the player's number in PES's database. PES has some players more than once, for different times of their career,
so a name can stand here twice. The celebration is then the same one, except for Beckham's three and Maradona's two: 23 different ones in all.
The last column says what we saw in one film of each.

| celebration | PES player number | player | what he does |
|---|---|---|---|
| 163 | 815 | David Beckham | runs and blows kisses with both hands |
| 164 | 857 | Pep Guardiola | claps above his head and puts his hands to his mouth |
| 165 | 866 | Xavi | puts a hand to his mouth, points up, then raises both arms |
| 166 | 970 | Francesco Totti | holds his belly as he runs, kneels at the boards and leans far back |
| 167 | 1631 | Ronaldinho | runs and waves a hand beside his head |
| 168 | 2089 | Rafael van der Vaart | puts a hand to his mouth, raises both arms, then punches the air |
| 169 | 2380 | Frank Rijkaard | jumps with both arms up, then shakes his fists with his team-mates |
| 170 | 2453 | Diego Maradona | runs up to the camera until his face fills the picture |
| 171 | 2586 | Zlatan Ibrahimović | stops and stands with his arms spread wide |
| 172 | 2826 | Paul Gascoigne | spreads his arms, leans his head back, then bows forward |
| 173 | 3497 | Diego Forlán | bends down, then jumps and punches the air |
| 174 | 4251 | Xabi Alonso | jumps and punches the air |
| 175 | 7511 | Lionel Messi | leans over the boards to a television camera, his hands at his face |
| 176 | 8639 | Gerard Piqué | runs and puts a hand to his mouth, then his team-mates hug him |
| 177 | 36714 | Arturo Vidal | runs with arms spread and holds a hand across his face |
| 178 | 42641 | Philippe Coutinho | runs with arms spread, puts a hand to his mouth, then lifts both fists |
| 179 | 113370 | Jan Koller | runs along the boards with arms spread, then lifts an arm to the crowd |
| 180 | 115976 | Guti | puts a hand to his mouth, throws both arms up and punches the air |
| 181 | 117559 | Diego Maradona | drops to his knees, hands over his face, then raises both arms to the sky |
| 182 | 118718 | David Beckham | runs with arms spread until his team-mates catch him |
| 183 | 121864 | Takefusa Kubo | runs with his head down and swings his arms, then a hug by the stands |
| 184 | 123447 | David Beckham | runs with arms spread, stops with his legs apart and raises both arms |
| 185 | 125740 | Krzysztof Piątek | slides on his knees, his forearms crossed in front of him |
| 186 | 130523 | Ronaldinho | as 167 |
| 187 | 133704 | Ronaldinho | as 167 |
| 188 | 134567 | Xavi | as 165 |
| 189 | 134583 | Pep Guardiola | as 164 |
| 190 | 134622 | Rafael van der Vaart | as 168 |
| 191 | 134632 | Frank Rijkaard | as 169 |
| 192 | 134666 | Jan Koller | as 179 |
| 193 | 134671 | Guti | as 180 |
| 194 | 134684 | Zlatan Ibrahimović (most likely) | as 171 |
| 195 | 136057 | Pep Guardiola | as 164 |
| 196 | 136067 | Frank Rijkaard | as 169 |
| 197 | 136074 | Xavi | as 165 |

## SYSTEM: the game's settings

`system.conf` holds the match settings (minutes, level, injuries and so on), stadium and weather, cutscenes, camera,
screen, sound, picture, keys and the folders of your games. The game makes it on the first start; change it in a text
editor or in the game's menus. With `--edit`, the one in your folder is used. [Everything about it](system-file.md).
