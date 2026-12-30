# Player skills of ours: what each card changes

The code and the rules are in [src/pes/player_skills](../../src/pes/player_skills/README.md), the decode in
[pes-re-special-players-decode](../re/pes-re-special-players-decode.md). This document holds the proof and the measurements.
When a computer player can trigger each card: [pes-re-card-triggers](../re/pes-re-card-triggers.md); PES's own 41 skills: [pes-re-skill-triggers](../re/pes-re-skill-triggers.md).

## Giving them

In the man's team file, in the list `skills` beside PES's ([team files](../edit.md)), given to the match program with
`--edit FOLDER` or `--home-file`/`--away-file`. The file of skills and `--skills` are gone (29.12.).

## Without a file nothing changes

- Four whole matches, main's `pes_match` (`0cff5b56a`) against this branch's, same seeds, every frame hashed: **149,393 frames equal**. Fine day (757-721, seed 7),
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
| Feint Artist | Neymar's kinds `0x5B`, `0x5C` become `0x7F`, `0x80`, `0x1407D9570` | computer players never ask for these two: 0 of 333 feint questions. Staged: the ball takes another flight | 5; staged 3 pairs | **hardly any in computer play** (below) |
| Lurker | Inzaghi's six places, `0x1405A5B20`, `0x1405948D0`, `0x14054C400`, `0x1405571C0`, `0x140563040`, `0x1405DC350` | the rules answer differently; place and runs do not change measurably | 13 pairs | **not shown** |
| Storming Full Back | R. Carlos's three, `0x140641690`, `0x140994090`, `0x140994C30` | overtaking allowed 6 times as often; place does not change measurably | 11 pairs | **not shown** |
| Thunder Free Kick | R. Carlos's free kick, `0x14080E9D0`, spin `0x14081CBE0` | a free kick at goal leaves at 124 km/h instead of 106; more swerve with the outside of the foot | 1 real kick, staged figures | shown |

Margins are 95 %. All Out and Sweeper Keeper were measured on 25.12., the others on 26.12. (with main's `9af1ebb94` merged in).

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

## What computer players reach (27-12-26)

Every rule of [pes-re-special-players](../re/pes-re-special-players.md) can be given to any player: 23 cards (skill bits 41 to 63, all used) and, beside them
in the same file, `Star` and `Celebration of NUMBER`. One hook on `0x140A62D90` and `0x140A641D0` picks the answer by the place that asks (`kPlaces`). Neymar's feints
are Feint Artist, his fall is Show Fall, Marcelo's sharp turn is part of Sole Trap.

**Celebration, seen** (`pes_match_emulate`, 701-702, 6 minutes, temporary prints): scorer 70201, seed 4, given 7511: PES asks, is answered 7511 and stores
scene 196893; seed 2, given 1631: scene 196934; without a celebration the stored scene is 0. On film (28-12-26, seed 2 from the game's own start): scorer 70220, given 1631, plays
another scene at the same goal than without. Not seen: a comparison with PES's picture.
**Star, seen** (30-12-26, 711 v 701, seed 4, five minutes, 1-1, shoot-out without extra time): `0x14048A580` goes through one team's penalty takers in their order and gives back the
first who has 82 or more in ability 5, the best of them, or whose number is a star's. With every man of 711 marked `Star` PES asked for 71103 and took him; without the mark the match is the same up to
frame 22,636, in the shoot-out, and another one from there. What the crowd does then was not listened to. Marcelo's turn: only read.

Counted in sixteen whole matches of the computer against itself (ten minutes each): how often a card gave the answer where PES asks. PES may have answered the same without it, and
an answer is not yet something one sees in play. In the first eight every man had sixteen cards and one of the seven with motions of their own; in the other eight every man had the
five that had not come up. The number is the busiest place in the busiest match, rounded down to a power of two.

| card | answers | card | answers |
|---|---|---|---|
| Turning Lean | 4,194,304 | Outside Touch | 256 |
| Lurker | 131,072 | Raw Strike | 128 |
| Curl Master | 65,536 | Step Master | 64 |
| Sweeper Keeper, Eighth Move | 8,192 | Nedved Drive | 32 |
| Storming Full Back, Box Crosser | 2,048 | Cut-in Touch, Switch Turn | 8 |
| Joga Bonito, Sole Trap, Roulette Touch | 1,024 | Thunder Free Kick (free kicks at goal are rare) | 4 |
| Feint Artist (a motion, not a feint) | 1 | Show Fall, Chapeau Touch, Sombrero Touch, Robben Drive | 0 |

All Out was not counted: it works in the port of the running pace, not in these hooks. Its effect is measured above.

The player page says of Feint Artist, Show Fall and Robben Drive "hardly ever used by COM", of Chapeau and Sombrero Touch "not used by COM". Traced ([pes-re-card-triggers](../re/pes-re-card-triggers.md), 28-12-26): Show Fall and Robben Drive
can come to a computer man but were never seen; the flick trap behind Chapeau and Sombrero, and Feint Artist's feints, he does not ask for (inferred). An effect on play is
shown for the three in the table at the top only.

**On the player page** (seen, skills given by file): ours stand first, because the page has ten lines and a man can have more skills. What a card does stands beside its name, in the column PES keeps for a second man.

**Eighth Move:** no reader of its mark was found. The names of the cards for Baggio 2344, Terry 2560, Jefferson 43297, Valdivia 9612 and van Persie 3582 are ours. **Traps:** `0x1425EC290` and its neighbours hold
motion numbers, and several equal player numbers (1630, 1631): a compare with `+0x90` or `+0x48` of an object is a motion, not a player.

## Open

1. Feint Artist's two feints are never asked for between computers; only its sole motions come up. To drop it, or to find what else of Neymar could be a card (his kind `0x9` at `0x1407DDD10`,
   his eight motions).
2. Lurker and Storming Full Back: a difference in play is not shown. Whoever wants it: more pairs, or a measure for what the mate-choosing rules do.
