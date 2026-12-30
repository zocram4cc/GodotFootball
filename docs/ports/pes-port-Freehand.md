# Freehand formations (30-12-26)

The setting `freehand` lets any player play any of PES's 13 positions on any spot of the half a formation is laid out on: ten centre-forwards, eleven
goalkeepers, no goalkeeper, all eleven on one spot. PES allows none of this, so this is our own addition. It is off unless asked for, and with it off a
match is PES's: a whole match of 45,353 frames was equal in every frame to main's program without this work (`fd6ca69e6`, same start, same seed).

How to switch it on: the row `Formations : Freehand` in the match settings, `freehand formations  on` under `match` in
[`system.conf`](../system-file.md), `--freehand 1` for `pes_match`, or the order `match HOME AWAY freehand 1`. With it on, the game plan moves
players ([below](#the-game-plan)); [team files](../edit.md) hold such formations. Below, "place 0" is the first player of the line-up, whom PES
keeps in goal.

Verdicts: **C** read in PES2021.exe's instructions; **SEEN** observed in a running match; **INF** concluded from the two; **OPEN** not known.

## What narrows a formation, and what freehand does

| where | what it enforces | evidence | freehand |
|---|---|---|---|
| our order `TEAM place` (`apps/pes_match_coach.cpp`) | positions 1 to 12; not the player in place 0 | our code | positions 0 to 12, every player |
| `0x141FC1590`: the formations of the game plan onto the team sheets, when a match loads and each time the plan is shut | exactly one goalkeeper, and it is the player in place 0; 2 to 5 defenders (CB, LB, RB); 1 to 6 midfielders (DMF to AMF); 1 to 5 forwards (LWF to CF). It changes positions until this holds | C: `0x141FC1A96` to `0x141FC1F2C`, position classes in the tables at `0x141FC253C`, `…2570`, `…25A4`, `…25D8`. SEEN: a team file of nonsense came out reshaped | PES's function runs, then the plan's formations are written over its result |
| `0x1408C5D50`: a player's spot on the sheet | places 1 to 10 only, depth up to 48 of 52 | C | written without the limit |
| `0x141FC1954`: a player's spot in metres | the player in place 0 stands on his goal line, wherever the plan has him | C | his own spot (`0x14051B3F0`, PES's own conversion) |
| `0x1408C5E90`: a position on the sheet | 0 to 12, nothing more | C | unchanged |
| `0x1408C5920`: the sheet into the copy the match plays by | nothing; while a change of players waits, it waits with it | C ([CoachMode](pes-port-CoachMode.md), 9) | unchanged |
| PES's "Change Formation" list, "Default" | formations PES offers; each has one goalkeeper | C | unchanged: a choice, not a limit |
| substitutions, the computer's coach | no rule about positions; the computer brings on the reserve goalkeeper for a sent-off one | [CoachMode](pes-port-CoachMode.md), 4 | unchanged |
| team files (`src/pes/saves/team_file.cpp`) | nothing: any position, x 0 to 104, y 0 to 52 | our code, tested | unchanged |
| our game plan screen | the player in place 0 drawn on the goalkeeper's point; players only swap places | our code | moves players, see below |

At kick-off PES arranges the men by their positions, not by their spots, and in play it moves the whole formation with the ball. That narrows nothing.

**Found on the way, and fixed for both settings.** Orders given before a match (the game plan offered in the menu) were shown by the plan but not
played: PES's game plan of the match had been made from the teams before the orders reached them. It is now made again after them (`RefillPlan`). Only
a match with such orders differs from before.

## Where the engine broke

PES's own limits keep it inside some of its tables. Each of these is wrapped in `apps/pes_match_overrides.cpp` and answers as before for every formation
PES allows.

| seen | cause | now |
|---|---|---|
| a segfault as the line-up screen showed, with ten forwards | `0x14150EE70` sorts the eleven for the line-up graphic into goalkeeper, defenders, midfielders and forwards, six places each; a seventh of one kind overwrites the next, and past the last the function's own frame (C) | no graphic of its own ("unknown formation", 27) and the men in their order |
| the program stopped on a read past a table, with all eleven of one class, such as eleven goalkeepers or eleven forwards | `0x140A40CA0` lists a side by class of position; its order table goes to ten of one class (C, SEEN) | all eleven of one class: listed in the squad's order. PES would read the zeros behind the table and, INF, list one man eleven times |
| an endless loop at frame 8,617 with 22 goalkeepers | `0x1408C31C0` walks the list of what a man's body has touched. Its nodes come from a pool PES hands out anew each physics step; the list of man 21 was never emptied (34 entries, no call of `0x141B97700`), so it took a node it already had and became a ring (SEEN with watchpoints) | such a ring is emptied before it is read, as PES empties the list |
| "function the layer does not hold" `0x14189FFE0` later in the same match | a physics path no match had reached | added to `tools/dev/translate/layer_addresses.txt`; the layer has to be built again |

## The game plan

On the team sheet, before a match or during it, with freehand on: **hold Confirm** on a player (PES's own "Hold down A to edit his position") or
**drag him with the mouse**. The page is then "Edit Position":

- arrows or d-pad move him, one step of depth or two of width a press;
- the mouse drags him, or puts him where you click;
- Y (the pad's X), the wheel, or "Select Position" at the foot turns through PES's 13 positions, GK included;
- Confirm or Return keeps it.

The goalkeeper is dragged like anybody else. A short Confirm takes a player up to swap him, as before. Players on one spot are reached in turn with the arrows. The formation's name counts the rows as
PES does ("0-10", "7-1-1", "0-0" for eleven goalkeepers). With a fluid formation the phase shown is moved; without, all three.

## Played

Whole matches of ten minutes, /a/ against /k/, `pes_match` with seed 7, each case on the home side, then on the away side. All ran to their end.
Metres are from the side's own goal line (depth) and from the pitch's middle line (width). "Plan" is where PES's own conversion puts the player's spot;
"play" is his mean place while the ball was in play. "Shape error" is the root mean square of play minus plan after taking away how far the whole team
had moved up.

| case (home) | score h:a | team's middle, plan / play | shape error | what happened |
|---|---|---|---|---|
| 11 goalkeepers | 0:24 | 20 / 7 | 18 | ten of them stay in the goal mouth, the eleventh goes to 18 m; no shot of their own, 19 saves |
| goalkeeper and 10 centre-backs | 0:1 | 14 / 15 | 8 | two back lines of five, at their widths; 89 % possession, no shot |
| 4-4-2 laid backwards | 0:0 | 30 / 39 | 22 | the "CBs" up top hang back at 30 to 36 m and the "CFs" at the back go up to 47 and 62: the positions rule, the spots only tilt them |
| 10 centre-forwards and a goalkeeper | 1:7 | 38 / 51 | 9 | five at 45 m and five at 65 m |
| 11 centre-forwards, no goalkeeper | 1:10 | 41 / 63 | 11 | nobody keeps goal; every shot on target goes in |
| 7-1-1 | 1:1 | 15 / 29 | 7 | seven in a line at 23 to 31 m |
| all on one spot | 1:1 | 25 / 45 | 16 | they spread out by position: GK at 9 m, defenders 34 to 43 m, striker 69 m |

| nonsense against nonsense | score | what happened |
|---|---|---|
| 11 goalkeepers v 11 forwards | 0:19 | saves 16, 42 shots |
| all on one spot v 7-1-1 | 0:0 | |
| 4-4-2 backwards v 10 centre-backs | 0:0 | 7 % possession for the backwards side |
| 22 goalkeepers, five minutes, extra time, penalties | 0:0, penalties 2:0 | not one shot; the player in place 0 stood in goal for the shoot-out |

Other whole matches: a change of preset tactics to another nonsense, substitutions, two sendings-off on one side (one the goalkeeper, whose position PES
gives to another player) and one on the other (red cards through a test switch that is not committed). Extra time and shoot-outs ran with 22 goalkeepers
and with everybody on one spot. A team file of nonsense (`--home-file`) was played as written, and reshaped with the setting off.

**Who does what** (SEEN):

- Several goalkeepers: the player in place 0 takes goal kicks and stands in goal at a shoot-out.
- No goalkeeper: the player in place 0 takes the goal kicks. At the one penalty seen, nobody stood in goal.
- Kick-offs: the forwards, as ever; with 11 goalkeepers, the player in place 10.
- Whether more than one player uses his hands in open play is OPEN: PES counts 19 saves for a side of eleven goalkeepers, not who made them.

**A match file repeats a freehand match:** the recorded match of 10 centre-forwards against a backwards 4-4-2 (3:5) repeated as the same match
(`--repeat`).

## The goalkeeper dragged away

His spot shows on the plan and changes nothing in play. In a match of ten minutes (/a/ against /k/, seed 7) the player in place 0, still a GK, was
dragged to the far corner of the plan (depth 47, width 99). He averaged 8.7 m from the middle of his goal line, the same as in that match with freehand
off and him left in goal. An order during the match (a slider, at frame 12,000) did not lose his spot: at full time the plan still had him in the
corner, and he had averaged 8.9 m.

## Known gap

The spot of the player in place 0 is kept in the program's memory, because PES's sheet has no room for it. A match resumed from a saved state (not
tested) would show him on the goalkeeper's point again. We expect the plan to show him right again the next time it is shut, because PES's own record of
the plan, which the saved state holds, keeps his spot.

## What stays odd

- Positions decide how a player behaves far more than spots do. A "centre-back" drawn up front plays as a centre-back.
- PES's line-up graphic has none for seven or more of one kind: it shows another formation's.
- With no goalkeeper, nobody takes over the goal. A goalkeeper sent off is replaced by PES's own rule, even in a formation that had eleven.
