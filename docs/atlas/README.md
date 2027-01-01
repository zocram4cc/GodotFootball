# What PES's tuning values change

PES keeps many of the numbers of a match in nine files, `common/match/constant/*.bin` in `Data/dt18_all.cpk`; a patch or mod may lay its own over them. These
pages say, for every value in them, who in PES's program reads it, what it is used for, and what raising or lowering it changes. They are made for people who
tune these tables. Many values turn out to be read by nothing.

The values themselves are not listed here. `python3 tools/dt18_atlas.py --pes21-root DIR` reads them from your own install and writes `dt18_values.md`: each
value's stock number, your install's number and the line from these pages. It needs the project built first ([README](../../README.md), step 4).
`--only tackle,trap` limits it to some objects, `--changed` to the values your install changes.

In all there are 1968 values (a family of like objects counted once), each explained on one of 86 pages: 917 have an effect, 161 are read and then not used,
and 890 are read by nothing.

## Subjects

[Passing and crossing](#passing-and-crossing) · [Shooting and finishing](#shooting-and-finishing) · [The ball, free kicks and set pieces](#the-ball-free-kicks-and-set-pieces) · [First touch, dribbling and feints](#first-touch-dribbling-and-feints) · [Tackling, blocking and marking](#tackling-blocking-and-marking) · [Goalkeepers](#goalkeepers) · [Contact, injuries and movement](#contact-injuries-and-movement) · [Team shape, runs and team moves](#team-shape-runs-and-team-moves) · [The computer's players and their mood](#the-computers-players-and-their-mood) · [Camera, pictures, gestures and the pad](#camera-pictures-gestures-and-the-pad) · [Stadiums](#stadiums) · [Training and test data](#training-and-test-data)

"Values" counts the fields of a page; lists count as one, with their number of values in brackets.

## Passing and crossing

These set how a pass travels: how fast a ground pass arrives, how high a lofted or through ball goes, how far the power gauge sends it, how far ahead of
the runner a through ball may be played and whom a human's button finds. Crossing is almost wholly fixed in the program; the file adds a few corrections.

| page | values | of them with an effect |
|---|---|---|
| [the ground pass](grounderpass.md) | 35 (46 values) | 28 |
| [the lofted pass](flypass.md) | 37 (52 values) | 34 |
| [the through ball](throughpass.md) | 97 (118 values) | 27 |
| [crosses: a few corrections](centering.md) | 28 (40 values) | 12 |
| [meeting a cross (no code asks for it)](centeringGet.md) | 1 | 0 |
| [running to meet a pass](passget.md) | 43 | 14 |
| [throw-ins](throwin.md) | 18 | 18 |

## Shooting and finishing

These set how fast and how steeply a shot leaves the foot. Who shoots, how far a shot misses and how it curls are not in this file.

| page | values | of them with an effect |
|---|---|---|
| [shots: speed and height](shoot.md) | 22 (52 values) | 20 |
| [penalties](penaltykick.md) | 13 | 13 |
| [how fast a human player's power bar fills](pes15Test.md) | 18 | 14 |

## The ball, free kicks and set pieces

The ball's own physics (drag, swerve, knuckling, bounce, roll) hold for every kick, and the computer's players use the same numbers to judge it. The position tables
only place the men when a corner, free kick or penalty is set up anew, not when one is won in play.

| page | values | of them with an effect |
|---|---|---|
| [the ball: drag, swerve, bounce, roll](ball.md) | 66 (186 values) | 55 |
| [free-kick long passes (no code asks for it)](freekick.md) | 3 | 0 |
| [where the computer shoots free kicks from, and throws to](ballplayerSetplay.md) | 9 | 6 |
| [where men stand when a corner or a free kick near the box is set up anew](positionCK.md) | 4 (88 values) | 4 |
| [where men stand when a penalty is set up and no other table fits](positionNone.md) | 4 (88 values) | 4 |
| [when the camera at a free kick or penalty switches back](cameraSetplay.md) | 9 | 9 |

The other corner tables: [4_1](positionCK_4_1.md) [4_2](positionCK_4_2.md) [4_3](positionCK_4_3.md) [5_1](positionCK_5_1.md) [5_2](positionCK_5_2.md) [5_3](positionCK_5_3.md) [6_1](positionCK_6_1.md) [6_2](positionCK_6_2.md) [6_3](positionCK_6_3.md). The other penalty tables: [2](positionPK_2.md) [3](positionPK_3.md) [4](positionPK_4.md) [5](positionPK_5.md).

The guide arrows of set pieces: [common](setplayGuideCommon.md) · [corner](setplayGuideCornerKick.md) · [far free kick](setplayGuideFreeKickFar.md) · [middle free kick](setplayGuideFreeKickMiddle.md) · [near free kick](setplayGuideFreeKickNear.md) · [goal kick](setplayGuideGoalKick.md).

## First touch, dribbling and feints

The first touch: how soon a man may play the ball after somebody else, how far ahead he puts it and how clean it is. The dribble file holds switches, not the
speed or the sharpness of dribbling.

| page | values | of them with an effect |
|---|---|---|
| [receiving and the first touch](trap.md) | 120 | 80 |
| [the close dribble](dribble.md) | 25 | 19 |
| [one switch for the dribble](feint.md) | 4 | 2 |
| [which stick movements make which feint](feintCommand.md) | 10 (1332 values) | 8 |
| [how far the ball runs at a touch, for the computer's man on the ball](ballplayer.md) | 23 (18772 values) | 4 |

## Tackling, blocking and marking

When a defender dares a standing tackle and from where, how far tackles and slides bend towards the ball, when a leg goes into a shot, which men need marking and
where the covering players stand. How close a marker stands is fixed in the program.

| page | values | of them with an effect |
|---|---|---|
| [the standing tackle and shoulder charge](tackle.md) | 40 | 27 |
| [the sliding tackle](sliding.md) | 5 | 3 |
| [blocking a kick](block.md) | 12 | 12 |
| [quick answers: take, tackle, slide, block](reaction.md) | 1 | 1 |
| [marking](defenceMark.md) | 77 | 27 |
| [covering behind the presser](defenceCover.md) | 33 | 26 |
| [one against one, cutting lanes, doubling up (only one value read)](defence.md) | 36 | 1 |
| [pressing a high ball (no code asks for it)](press.md) | 1 | 0 |
| [closing down the carrier (no code asks for it)](matchup.md) | 12 | 0 |

## Goalkeepers

His reaction time, how far a save may be turned to the ball, when he collapses onto it, and how he throws or kicks it out.

| page | values | of them with an effect |
|---|---|---|
| [the goalkeeper](gk.md) | 29 | 22 |
| [where the keeper's long ball goes](goalKick.md) | 8 | 8 |

## Contact, injuries and movement

What a collision does (nothing, a stumble, a fall), how men keep out of each other's way and how a man without the ball moves. Injuries are decided in the
program, not by these files.

| page | values | of them with an effect |
|---|---|---|
| [collisions](contact.md) | 18 | 18 |
| [shoulder to shoulder and shielding](pairAnime.md) | 34 | 7 |
| [injury damage (no code asks for it)](injury.md) | 11 | 0 |
| [keeping out of each other's way](avoid.md) | 18 | 8 |
| [running or stepping with eyes on the ball](freemove.md) | 14 | 8 |

## Team shape, runs and team moves

How high the back line stands, how far apart and how wide the lines are, the runs into space and how many may make them, and which team moves may happen at all.

| page | values | of them with an effect |
|---|---|---|
| [the shape of the team](basePosition.md) | 220 | 120 |
| [runs into open space](spaceRun.md) | 60 | 37 |
| [how many may make each run at once](selectorVision.md) | 6 (30 values) | 6 |
| [the run across the defence](diagonalRun.md) | 21 | 14 |
| [how fast a man goes to offer himself](support.md) | 39 (58 values) | 8 |
| [which of the 48 team moves may happen](subConcept.md) | 3 (50 values) | 3 |
| [the run that breaks the last line (no code asks for it)](lineBreak.md) | 14 | 0 |
| [the overlapping full-back (no code asks for it)](overlap.md) | 7 | 0 |
| [drifting away from a marker (a run that never happens)](pullAway.md) | 15 | 1 |
| [one-twos and combinations (no code asks for it)](combination.md) | 11 (57 values) | 0 |
| [despite its name, the pause before a man takes his set-piece place](moveOnPass.md) | 5 | 2 |

## The computer's players and their mood

Most of these names suggest how the computer's players behave or how a team feels, but no code reads them.

| page | values | of them with an effect |
|---|---|---|
| [difficulty levels (no code asks for it)](cpuLevel.md) | 8 (272 values) | 0 |
| [playing styles (no code asks for it)](playStyle.md) | 1 (462 values) | 0 |
| [motivation (no code asks for it)](motivation.md) | 2 | 0 |
| [team mood (no code asks for it)](teamEmotion.md) | 8 (28 values) | 0 |
| [how well a human plays (no code asks for it)](pesSmart.md) | 93 | 0 |
| [a human's habits (no code asks for it)](userPlayTendencyTest.md) | 21 | 0 |
| [the computer's man on the ball: analysis (empty)](ballplayerAnalyze.md) | 1 | 0 |
| [clearances (empty)](ballplayerClear.md) | 1 | 0 |
| [dribbling (empty)](ballplayerDribble.md) | 1 | 0 |
| [feints (empty)](ballplayerFeint.md) | 1 | 0 |
| [passes (empty)](ballplayerPass.md) | 1 | 0 |
| [plan of play (empty)](ballplayerPlayImage.md) | 1 | 0 |
| [shots (empty)](ballplayerShoot.md) | 1 | 0 |
| [the keeper with the ball (no code asks for it)](ballplayerGk.md) | 14 | 0 |
| [test switches (no code asks for it)](ballplayerDebug.md) | 4 (110 values) | 0 |

## Camera, pictures, gestures and the pad

The camera file holds only the setting Dynamic Wide. Here too are the marks out of ten after a match, the players' gestures and a few rules of the pad.

| page | values | of them with an effect |
|---|---|---|
| [the Dynamic Wide camera](cameraInplay.md) | 60 | 23 |
| [match ratings](rating.md) | 39 (129 values) | 27 |
| [gestures during play](inplayDemo.md) | 7 | 6 |
| [Master League's match photos](mlScreenShot.md) | 19 (323 values) | 19 |
| [changing the steered player (no code asks for it)](cursor.md) | 4 | 0 |
| [releasing a button](command.md) | 7 | 4 |
| [a small mode of play with few men](modeMatchup.md) | 9 (51 values) | 9 |

## Stadiums

The free space around each pitch: where the boards stand, where men come on, where coaches, stretcher and photographers may be.

| page | values | of them with an effect |
|---|---|---|
| [the space round one stadium's pitch (one page for 83 stadiums)](demoarea_st000.md) | 28 (83 values) | 26 |
| [the standard table for a stadium without its own](studiumPositionData.md) | 28 (83 values) | 0 |

## Training and test data

Training exercises, and scripted situations Konami used to test motions.

| page | values | of them with an effect |
|---|---|---|
| [training exercises](tutorialNone.md) | 66 (530 values) | 66 |
| [a training setting (no code asks for it)](tutorialSetting.md) | 1 | 0 |
| [test situations for blocking (no code asks for them)](blockDebug.md) | 41 | 0 |
| [motion tests: dribbling](animeAgingDribble.md) | 11 | 0 |
| [motion tests: running](animeAgingFreeMove.md) | 6 | 0 |
| [motion tests: kicks](animeAgingKick.md) | 6 | 0 |
| [motion tests: trapping](animeAgingTrap.md) | 14 | 0 |
| [one team number (no code asks for it)](teamId.md) | 1 | 0 |

## What dt18 holds

Nine files, nothing else:

| file | objects | is it a knob? |
|---|---|---|
| constant_player.bin | 36 | yes: kicks, touches, duels, dribbling, the keeper |
| constant_match.bin | 27 | partly: ball physics, cursor, throw-in, cameras; several tables that nothing reads |
| constant_team.bin | 16 | yes: positions, runs, marking, team concepts |
| constant_positionCK.bin | 10 | hardly: where the men are put when a corner or free kick is loaded or repeated, not in play |
| constant_positionPK.bin | 5 | hardly: the same for penalties, for the first instants of each one in a shoot-out |
| constant_shootAging.bin | 21 | no: scripted situations for Konami's own test of the shot-block motions |
| constant_stadium.bin | 84 | no for the play: free space around the pitch of each stadium, for walk-on scenes and throw-in and corner run-ups |
| constant_tutorial.bin | 2 | only in training |
| constant_tutorialConsole.bin | 26 | only in training |

The 4cc patch replaces three of them: constant_match, constant_player and constant_team.

## How to read a page

- **For the patch** says what the values of the installed 4cc table that we looked at do, and what some other values would do. If you have another
  version, `tools/dt18_atlas.py` shows yours.
- **in file** is the offset inside the object's record in the unpacked `.bin`; **in memory** the offset inside the object in the
  running game (the first field lies at +0x8, behind the class pointer). They differ where bools are packed and where lists
  lie apart.
- **state**: *live*; *read, switched off* (a `use` field of the same object is off in the stock file, so the value waits);
  *read, result unused* (the exe fetches the value, and what it makes of it goes nowhere);
  *read, no effect at stock*; *no reader found*; *not explained yet*.
- **read by** gives the start address of every function that loads the field, in the unpacked image of PES 2021 1.x that the
  rest of `docs/re` uses. An address is evidence: whoever doubts a line can open it there.
- Statements on a page are seen in code unless they say *measured*, *not proven* or *not known*. What follows for a whole match (more goals, fewer fouls) is reasoned from the calculation and proven only where *measured* stands. The words for what happens on the pitch are
  our reading of the calculation.
- One step of the match is 1/54 s. Abilities are the values in the match, 40 to 99, after condition and tiredness.

## How the readers were searched

1. **Names and offsets.** PES keeps, for each object, the loader of its own development JSON files next to the loader of the
   shipped records. Both were run in an emulator: the first gives name, type and place in memory of every field, the second
   the place in the file. `tools/dev/dt18/fieldmap.py`.
2. **The way in.** All objects hang in one registry with 234 places. There are two functions that hand out an object by its
   number (`141E5D4C0`, `141E5CA20`), called from 379 places. For each call the number was worked out; those that take it from a
   variable ask for a stadium, a tutorial or a position table. A third function, `141E5D430`, turns a **name** into a number; its list holds the
   fifteen position tables and nothing else.
3. **From there** the pointer is followed through registers, the stack, calls and returned values, and each load through it is
   noted with object, offset and instruction, whole-block loads and indexed loads included. `tools/dev/dt18/readers.py`. Where a value is only
   **copied**, the copy was followed too: many copies are never looked at, and those fields are marked *read, result unused*.
4. **Kept pointers.** In a memory image of a running match the addresses of all objects were searched as values. Outside the
   registry and dead stack space only `cursor.o` is kept by somebody, and `trap.o` by a neighbour in the heap.
5. What remains out of sight: code that the copy protection runs in its own machine. A field marked *no reader found* could still be
   read there; nothing so far suggests it, and the pages say where a hard-coded twin of the value was found.

**Proof by running.** Our match repeats exactly: same teams, same seed, same pictures. The same match (extra time, a shoot-out, one foul, one change) was played from the real folder three times, 41,564 pictures each,
all the same, and then from a folder whose fields hold nonsense (`tools/dev/dt18/other_root.py`, `same_match.py`):

| nonsense in | outcome |
|---|---|
| the reader-less fields of `shoot`, `trap`, `grounderpass`, `flypass`, and 38 objects nobody seemed to ask for, the position tables among them | the same match but for the men's places at the beginning of each penalty of the shoot-out: the `positionPK` tables. That is how the third way in was found |
| 410 more reader-less fields, of 25 objects | **another match from picture 1,057 on.** Halving the list led to one field, `throughpass.searchLengthMin`, and from there to a fault in the search: functions with a very large stack lost their arguments. Mended; ten fields of `throughpass` got readers, no other object changed |
| the same without those ten: 1,411 fields of 52 objects, those *read, result unused* among them | the same match, 41,564 of 41,564 pictures |
| `shoot.normalShootGageMax` 70, as a control | another match from picture 5,064 on, 1:0 instead of 0:0 |

139 values without a reader were not among them, because their place in the file was not known then (`rating`, `teamEmotion` and seven others). It is now (`tools/dev/dt18/places.py`), and a match with all 14,994 values scrambled was the same for the 21,586 pictures it was played, about half of it. It was broken off for want of time; the whole one is still to be played.
`teamId` stays out: its field lies beyond its record.

What this cannot show: a table that is used only at loading, in the menus or in a case that did not come up in that match. `injury.o` needs a match with an injury, which is still to be played.

**Two faults of the search, found by running.** It lost its arguments in functions with a very large stack frame (ten fields of `throughpass`), and it lost what lies behind a pointer when a function ends in a jump to another
(`basePosition.mfLineScore_adjustMax`). Both are mended, and the last kind of blind spot, calls through a table of functions and pointers stored elsewhere, was looked through by hand: ten calls and nine stores, none of which hands on a table with
an unread field. 

**The final proof.** With the mended search, all 14,855 values that it calls unread or without effect, and whose place in the file we know, held nonsense **at the same time**, every one of them really different from the installed value. The match was the
same as from the real folder: 41,564 of 41,564 pictures, in the ball, the men, the display, the cameras and everything else but load times. The partial runs in the table came before it; in them 655 whole numbers happened to hold the test value already.

A search that finds a reader is not yet an explanation, so the calculation was then read function by function, with the
decompiler, and checked in the machine code where the decompiler had to guess.
