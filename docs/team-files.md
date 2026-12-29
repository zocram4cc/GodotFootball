# Team files

A team file holds one team in plain text: its squad, its players and its tactics. You can take a team out of a save of
PES 2017, 2018, 2019, 2020 or 2021, change it in any text editor, and play it in a match in place of the team of the
same number.

## Taking a team out of a save

The save is the file `EDIT00000000` in the game's `save` folder under `Documents/KONAMI`. It is only read.

```sh
pes_teams path/to/EDIT00000000                  # the teams in the save, with their numbers
pes_teams path/to/EDIT00000000 711 my.team      # team 711 as a team file
pes_teams --check my.team                       # reads the file and says what is wrong, with the line
```

`pes_teams` is built into `build/apps/`.

## A whole save as an EDIT folder

```sh
pes_teams --export path/to/EDIT00000000 my-edit
```

writes every team of the save into `my-edit/teams/`, one file a team, named by its number and name (`702-a.team`). Add
`--force` to write over files that are there; without it nothing is written when one of the teams is.

Start a match with `--edit my-edit`: each side's team comes from the folder when it has it, else from the installed
game. A team without players stays the game's. `--home-file` and `--away-file` take one file each and go before the
folder. The files are yours alone: the game reads them and never writes them.

In the folder the number at the start of a file's name counts and the rest is for you; the team inside must have that
number. Two files with the same team are refused.

## The file

`#` starts a comment. The file is read from the top, in this order.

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
models pes 2019
```

Which install the team's models, kits, boots and gloves come from, PES 2014 to 2021. A team taken out of a save names
the save's own game; change it if your models are in another one.

```text
players
# all 77: every ability 77. One that differs stands behind it: all 77 but spd 80, fin 99
  9   70009  "Some Name"  "NAME"  CF  24 180  75 right 2 3 4 1  all 77 but spd 80
  1   70001  "Keeper"     "K"     GK  31 190  84 left  1 1 4 2  all 77
```

One line a man: shirt number, player id, name, name on the shirt, position, age, height in cm, weight in kg, stronger
foot, weak foot use and accuracy (1 to 4), form (1 to 8), injury resistance (1 to 3), abilities (40 to 99).

**The first eleven lines start, the rest are the bench, in this order.** Move a line to change the line-up.

The abilities are `all 77`, with the ones that differ behind `but`. A man with many different ones has a row of 25
numbers instead. Their short names:

| | | | | |
|---|---|---|---|---|
| `off` offensive awareness | `ctl` ball control | `dri` dribbling | `tig` tight possession | `low` low pass |
| `lof` lofted pass | `fin` finishing | `hea` heading | `plk` place kicking | `cur` curl |
| `spd` speed | `acc` acceleration | `kpw` kicking power | `jmp` jump | `phy` physical contact |
| `bal` balance | `sta` stamina | `def` defensive awareness | `win` ball winning | `agg` aggression |
| `gk` goalkeeper awareness | `cat` catching | `clr` clearing | `rfl` reflexes | `rch` reach |

A `-` stands for an ability the man does not have.

```text
skills
  9  "Some Name"  Goal Poacher | Heading, First-time Shot | com Trickster | also SS A, RWF B
  1  "Keeper"     - | GK Long Throw
```

The man's number, his name (only there for you to read), his playing style (`-` for none), his skills, then, if he has
any, the computer's playing styles (`com`), the other positions he can play (`also`, `A` or `B`) and his goal
celebrations (`celebration 12, 163`). At his own position he is an `A` without saying.

Our own skills stand in the same list as PES's: All Out, Sweeper Keeper, Feint Artist, Lurker, Storming Full Back,
Thunder Free Kick, Joga Bonito, Step Master, Cut-in Touch, Curl Master, Show Fall, Sole Trap, Roulette Touch, Chapeau
Touch, Sombrero Touch, Turning Lean, Raw Strike, Box Crosser, Eighth Move, Switch Turn, Nedved Drive, Outside Touch and
Robben Drive. `Star` makes the crowd greet him as it does PES's stars.
[What they do](../src/pes/player_skills/README.md).

A goal celebration is a number: 1 to 162 are the ones PES's editor offers, `-` is none. On from 163 come the
celebrations PES keeps for single players; the game writes behind `#` whose each one is.

```text
looks
  9  skin 2  boots 55   gloves 11   sleeves 2  inners 0  socks 1  untucked no
```

What he wears, by the game's own numbers. Skin 7 is no skin.

```text
rest
  9 312 4:ab01 84:504c414345
```

What a man's record in the save holds that has no name here yet (motions, the face editor's settings): the record's
size, then, for each stretch that is not zero, its place and its bytes in hex. The game keeps it so that nothing is
lost. Leave it as it is; a man without such a line has nothing there.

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
  attack 2            Defensive 6              # the man it is for
  defence 1           Gegenpress
  defence 2           Counter Target 9
  formation   kick-off          in possession     = kick-off
    1         GK   52   3       GK   52   3
    2         CB   63  10       CB   63  12
    ...                                          # eleven lines, one for each man who starts
preset 2 = preset 1
```

Three presets; a match starts with the first. The formation has three columns: kick-off, in possession and out of
possession. Each cell is a position, then x from the left touchline (0) to the right (104), then y from your goal line
towards theirs (up to 52). Line 1 is the first man in the player list, line 2 the second, and so on. A formation that
is the same as one to its left is not written again: its head says `= kick-off` or `= in possession`. A preset that is
the same as an earlier one is one line, `preset 2 = preset 1`.

The advanced instructions are `off`, Hug the Touchline, False No. 9, False Full Backs, Attacking Full Backs, Wing
Rotation, Tiki-Taka, Centring Targets, Defensive, False Winger, Anchoring, Swarm the Box, Deep Defensive Line,
Gegenpress, Tight Marking, Counter Target and Wing Back. Defensive, Anchoring and Counter Target are for one of your
men: write his number behind them. Tight Marking takes the number of the opponent to mark, as the save holds it.

```text
set pieces   long free kick 9, short free kick 9, 2nd taker 1, left corner 9, right corner 9
             penalty 9, captain 1, join attack 4 5 -
auto         substitutions off, offside trap off, change preset tactics off
             change attack/defence level off, switch preset tactics off, lineup select off
```

`join attack` is the three men who go forward for set pieces.

## Naming a man

Where the file asks for a man, write his shirt number. If two wear the same number, write `@` and his line in the player
list instead: `@3` is the third. `-` is nobody.

## Words and numbers

Capitals do not matter. The names of settings, skills, playing styles and instructions are the ones PES 2021's English
menu uses, taken from its `all.str` text file. A save can hold a value that has no name. Such a value stands as a
number, and the file keeps it as it is.

## What the game does not know

A word or a line this version does not know is skipped, and you are told with its line number. So is a skill that is
spelled wrong: the message gives the nearest name. A value that cannot be read, such as a slider of 19 or an unknown
position, is refused: that team is not taken.

## What older games lack

A team keeps only what its game had. Nothing is filled in from a later game. In a match, a man without tight possession
or aggression gets his one number if all his abilities are the same, and otherwise his dribbling and ball winning; write
your own into the file to choose others.

| game | it has no |
|---|---|
| PES 2017 | tight possession and aggression; the skills Double Touch, Cross Over Turn, Step On Ball Control, Chip Shot Control, Dipping Shot, Rising Shots, No Look Pass, GK High Punt, Penalty Specialist, GK Penalty Saver, Interception, Long Range Shooting and Through Passing; the playing styles Roaming Flank, Cross Specialist, Orchestrator and Full-back Finisher; the instructions Defensive, False Winger, Anchoring and Wing Back; Switch Preset Tactics |
| PES 2018 | what PES 2017 lacks, except that it has Defensive, False Winger and Wing Back |
| PES 2019 | tight possession and aggression; the skills Long Range Shooting and Through Passing; Anchoring |
| PES 2020 | nothing that PES 2021 has |

A team file holds no kits, colours, manager, goal celebrations, kicking and running styles or face shapes. In a match
those come from the installed game.
