# Player skills of ours: what each card changes

The code and the rules are in [src/pes/player_skills](../../src/pes/player_skills/README.md), the decode in
[pes-re-special-players-decode](../re/pes-re-special-players-decode.md). This document holds the proof and the measurements.

## Giving them

A text file, one player a line (`115894: All Out`), given to the match program with `--skills FILE`. The Godot match scene hands the option on:

```
tools/godot.sh res://match/pes_match.tscn -- --pes21-root DIR --home 757 --away 721 --skills /path/to/skills.txt
```

Seen on 26.12.: the scene starts `pes_match` with `--skills` and the given path.

## Without a file nothing changes

- Four whole matches, main's `pes_match` (`84f061649`) against this branch's, same seeds, every frame hashed: **149,393 frames equal**. Fine day (757-721, seed 7),
  rain (730-747, seed 11, stadium 29), extra time allowed (712-744, seed 13), with coach orders (740-703, seed 14).
- `pes_match_check`, the first 39,000 frames of seed 7: the replaced functions this branch touches have **0 differing calls**: the squad row `0x141FE9B00`
  (46 calls), running (13 functions, `0x1406CBF70` 112,930 calls among them), coming out for a ball `0x142115100` (6,775).
  Two functions this branch does not touch differ in the same run, `0x140682770` (12 of 21,587 calls) and `0x142112A50` (1 of 7,327): both known, their
  READMEs say why ([line_places](../../src/pes/line_places/README.md), [keeper_save](../../src/pes/keeper_save/README.md)).
- The other card rules run PES's translated function unchanged when no list is given (`ByTheRuleFor`).

## The cards

| card | PES's rule, and where | measured with and without | matches | verdict |
|---|---|---|---|---|
| All Out | Bolt is not held to 93 % of his top pace without a task, `0x1406CC720` | top speed off the ball +0.55 km/h (±0.14, from 26.8) | 8 pairs | shown |
| Sweeper Keeper | Neuer's five places, `0x1409DF7D0`, `0x1409E0390`, `0x1421162C0`, `0x140585020`, `0x142104C90` | 2.8 m farther from his goal line (±0.4, from 8.6) | 8 pairs | shown |
| Feint Artist | Neymar's kinds `0x5B`, `0x5C` become `0x7F`, `0x80`, `0x1407D9570` | computer players never ask for these two: 0 of 333 feint questions. Staged: the ball takes another flight | 5; staged 3 pairs | **no effect in computer play** |
| Lurker | Inzaghi's six places, `0x1405A5B20`, `0x1405948D0`, `0x14054C400`, `0x1405571C0`, `0x140563040`, `0x1405DC350` | the rules answer differently; place and runs do not change measurably | 13 pairs | **not shown** |
| Storming Full Back | R. Carlos's three, `0x140641690`, `0x140994090`, `0x140994C30` | overtaking allowed 6 times as often; place does not change measurably | 11 pairs | **not shown** |
| Thunder Free Kick | R. Carlos's free kick, `0x14080E9D0`, spin `0x14081CBE0` | a free kick at goal leaves at 124 km/h instead of 106; more swerve with the outside of the foot | 1 real kick, staged figures | shown |

Margins are 95 %. All Out and Sweeper Keeper were measured on 25.12., the others on 26.12. (with main's `912e16d62` merged in).

### How it was measured

- Pairs: the same teams and seed, five-minute halves, once without and once with the card for the men it is meant for (both teams' forwards for Lurker, full
  backs for Storming Full Back). Places are read from the frames while play runs.
- Rules: a program of its own (not committed) asked PES's function twice on the same memory, with and without the card, and left PES's answer standing.
  Asking twice itself leaves traces: the match it counted in drifts from the one without it. The counts compare the two answers to one question.

### Lurker

Four matches, the forwards' questions:

| rule | without | with |
|---|---|---|
| may he start his run (41,216 questions) | yes to 46.8 % | yes to all |
| does he wait by the box (6,386) | never | 60 times |

13 pairs, 68 player-matches, while their side has the ball:

| | without | with the card, difference |
|---|---|---|
| distance from his own goal line | 64.3 m | -0.1 ± 2.1 m |
| runs forward (over 4 m/s) a minute | 8.2 | +0.6 ± 0.8 |
| time in the opponents' box | 10.5 % | -0.5 ± 2.4 points |
| time level with their last line | 15.5 % | -0.7 ± 1.6 points |

The card changes each match from the kick-off on, so it is active; what it changes is not where he stands or how often he runs, as far as this many matches
can tell. Not looked at: what the mate PES no longer picks him for would have had to do (`0x14054C400`, `0x1405571C0`, `0x140563040`).

### Storming Full Back

Four matches, the full backs: "may he overtake the man with the ball" (46,579 questions) is yes 95 times without and 602 with.

11 pairs, 38 player-matches, while their side has the ball:

| | without | with the card, difference |
|---|---|---|
| distance from his own goal line | 37.1 m | +0.9 ± 2.0 m |
| time in the opponents' half | 22.3 % | +2.9 ± 3.3 points |
| times he passes the man with the ball, a match | 3.0 | +0.5 ± 0.8 |

### Feint Artist

The match only upgrades a feint it was asked for. In five matches, one of them with every man given all of PES's 41 skills, PES asked 333 times and never for
kind `0x5B` or `0x5C` (feint type `0x1A`). INF: these two come from a human's stick; our matches are computer against computer.

Staged (every feint question turned into `0x5B` or `0x5C`), three seeds, same match until the feint is done:

| seed | highest ball in the 2.5 s after, without / with | farthest the ball gets from him |
|---|---|---|
| 7 | 2.6 m / 4.6 m | 6.7 m / 1.5 m |
| 11 | 2.7 m / 1.6 m | 16.6 m / 4.0 m |
| 12 | no feint was carried out | |

### Thunder Free Kick

Computer players took a free kick at goal once in the eleven matches that were watched for it (seed 11, staged feints, 26.6 m). The same kick from the same
match, with and without the card: PES's figure 96.2 → 113.2 km/h, the ball in the frames 105.6 → 124.2 km/h, 15 m covered in 0.58 → 0.47 s.

PES's function on a running match's memory with the ball placed by us, straight in front of goal, stick level:

| distance | without | with |
|---|---|---|
| 20 m | 93 km/h | 110 km/h |
| 25 m | 98 | 115 |
| 30 m | 102.6 to 103 | 120 |
| 40 m | 102.6 to 113 | 130 |

The lower figure without the card is a kicker of power 60, capped by it; the upper one needs 85. With the card the cap (140) was never reached.

Swerve: 12 real kicks, asked again as taken with the outside of the foot. PES's spin figure is 2.0 to 7.8 times as large with the card in 9, the same in 3.
As the kicks were actually taken in the four matches of the paired rules (8 of them), the answer was the same with and without the card.

## Handover, 26 December (sprint ended mid-work)

**Order standing (owner):** every special-player rule becomes a generic card; where computer players cannot reach it, the card's description in the game says so
("No effect on COM players."); Feint Artist stays; no invented cards; team rules are to be reported, not built.

**Built, not measured:** 23 cards, every rule of [pes-re-special-players](../re/pes-re-special-players.md), "All places, scanned again", except the goal
celebrations and the crowd's "star" cue; skill bits 41 to 63 are all used. One hook on `0x140A62D90` and `0x140A641D0` picks the answer by
the place that asks (table `kPlaces`, checked sorted at compile time). The player page lists the cards. Only Feint Artist says "no effect on COM
players" in its line. Checked: whole test suite 381 of 381 passed (3 install tests skipped, `pes_layer_answers` not run); without `--skills` the first
5,000 frames of a match equal main's byte for byte; with every card for everybody the match differs (25,275 against 28,331 frames). Grouping: Neymar's feints, list feint, sole feints and goal-scene value are Feint Artist (Marcelo's turn goes with it, the same
rule), his fall is Show Fall; Neuer's motion flag went into Sweeper Keeper.

**Missing:**
1. The player page with cards has **no picture**: long lines may be cut or squeezed. The note is in the name line, not in a description of its own.
2. No test that each card answers as PES does for its player, none for the note; no measured effect of any new card, nor of Lurker with its 22 places.
3. COM notes: a counter shows the computer reaching one rule that the code reading had called pad-only (`1407DA269`), so that reading is incomplete. Joga
   Bonito and Step Master therefore carry no note; Feint Artist's rests on matches, not on the code path. Read the computer's feint commands completely.
4. The goal celebrations (35 players) are not carded: the owner's or Main's decision.
5. Names of the cards for unnamed players (2344, 2560, 43297, 9612, 3582) are working names; what "Eighth Move" changes is unknown.

**Next step:** a picture of the player page with a `--skills` file; count in a running match which of the new hooks ever answer (a temporary counter, printed
on each answer: the program ends without running destructors).

**Traps:** `0x1425EC290` and its neighbours hold motion numbers, and several equal player numbers (1630, 1631): a compare with `+0x90` or `+0x48` of an object is a motion,
not a player. `keeper_rush` and `running` are by hand and ask `HasOnThePitch` themselves.

**Commands:** layer `tools/build_pes_layer.sh --exe $PES_EXE --out build/pes_layer` with a temporary `src/pes/zz_layer/pes_adapter.cpp` of `PES_REPLACE(ADDR)`
lines for functions that must be replaceable; the one of this day is `libpestranslated-36.a` (the next to number is 37), built from main of 26.12.
morning, and it has every function the cards replace. Then `cmake -B build -DGF_PES_FRAME_LAYER=<that file>` and build.

## Open

1. Feint Artist has nothing to do in a match between computers. To drop it, or to find what else of Neymar could be a card (his kind `0x9` at `0x1407DDD10`,
   his eight motions).
2. Lurker and Storming Full Back: a difference in play is not shown. Whoever wants it: more pairs, or a measure for what the mate-choosing rules do.
