# When a computer player can trigger each card

The owner, 28-12-26: "trace them by code one by one and see if and when it is possible for the AI to trigger them; when we've done with the 'parity' work, then
we will make them more effective." This is that trace: for every card of [player_skills](../../src/pes/player_skills/README.md), from the place that asks the
player's number up to the decision that leads there. Nothing about effects, and nothing changed.

**Verdicts.** YES: computer players reach the place in ordinary play. RARELY: they reach it, but one named condition is rare. NO: a condition a computer
player does not meet, named. **CONFIRMED**: seen in a match, or the whole chain read with nothing in it a computer player lacks. **INF**: inferred from the
code. **OPEN**: not settled; what blocks it is said. Image: `pes_full.bin`. "Seen" counts are of four headless computer matches (757-721, seeds 7, 11, 13,
14, no cards; §4); "answers" is the count of the sixteen card matches in [pes-port-PlayerSkills](../ports/pes-port-PlayerSkills.md). Not seen is not NO: a NO
names its condition.

## 1. How a computer player's feint or turn gets to a card

Most of the pad-looking rules hang on one number, the **command** of a player's order (order `+0xDC`, copied at `0x1407DD73E`).

`0x1407DD700` (state table `0x1425E2728`, entry `+0x68`) → `0x1407DDD10` → `0x1407D9F90` (command → feint kind, table `0x1425EC130`, two columns for the two
sides; a command of 0x2C or more is the kind itself, `0x1407DA1A2`) → `0x1407D9570` (a gate that swaps some kinds for players PES names). Command 0x0C goes to
`0x1407DA3C0` instead (turns and cuts, `0x1407DA105`).

Commands 0 to 7 are **families**, expanded by `0x1407D8E20` (table `0x1407D91E8`) into one concrete command, with a random roll of the player
(`0x1406E6BF0`) and his skills:

| family | function | commands it can give | computer source found |
|---|---|---|---|
| 0 | `0x1407D7DC0` | 0x11, 0x14, 0x18, 0x1B, 0x1C, 0x1D; 0x1F or 0x22 by `0x1407D81A0` | none |
| 1 | `0x1407D80C0` | 0x08, 0x09, 0x0A, 0x0B | `0x142133950` (`0x142133C18`), `0x142136330` (`0x14213687E`) |
| 2 | `0x1407DBE90` | 0x14, 0x1B, or none | none |
| 3 | `0x1407DC3B0` | 0x11, 0x1C (0x1F, 0x22) | `0x142136330` (`0x14213687E`) |
| 4 | `0x1407DC3B0` | 0x11, 0x1D (0x22) | `0x142136330` (`0x142136863`) |
| 5 | `0x1407DBDE0` | 0x18, or none | none |
| 6, 7 | `0x1407DC280` | with skill 0 (Scissors) 0x08 or 0x0A, else 0x0B | 6 is the empty order's value (`0x142119DD2`), left by `0x1421373A0` |

Concrete commands written by the computer's think units: 0x0C (`0x14212D0FE`, `0x14213676D`, `0x142130B46`), 0x08 or 0x09 (`0x14213079E`), 0x0A
(`0x1421307A6`, INF the same order), 0x0B (`0x142130800`), 0x11 (`0x142131671`), 0x14 (`0x14212D872`). A scan of every store of the number 0x1A found none
in the computer's code; a value taken from a table would escape that scan.

**What arrives at the feint state** (`0x1407DDD10`, four matches, CONFIRMED):

| command | seed 7 | 11 | 13 | 14 | what it is |
|---|---|---|---|---|---|
| 0x0B | 14 | 20 | 14 | 15 | feints (kind 0x39/0x3A) |
| 0x0C | 96 | 66 | 86 | 211 | turns and cuts |
| 0x11 | 2 | 9 | 0 | 32 | kinds 0x3F/0x40 |

Nothing else came: no family (0 to 7), no 0x08 to 0x0A, 0x14, 0x18, 0x1A, 0x1C, 0x1D or 0x23. So the writers of 0x08 to 0x0A exist but did not send one.
Their branch (`0x1421306EE` to `0x1421307A6`) needs a value `+0x38` of 0 and a man with skill 0, Scissors, or playing style 0 (`0x142130704`,
`0x142130719`). The families `0x142136330` writes go into an order of kind 1 (`0x142136840`), not 4, and none reached the state.

## 2. All cards

| card | PES's man | trigger, in football words | computer players | rarest condition | seen, seeds 7/11/13/14 |
|---|---|---|---|---|---|
| All Out | Bolt | running without a task at the ball | YES, CONFIRMED (measured) | none; side's `+0xB6E0` clear, `0x1406CC720` | not traced |
| Sweeper Keeper | Neuer | keeper placing himself, coming out, clearing | YES, CONFIRMED (answers) | there before the opponent with team byte `+0xB6DE`, `0x1421164C2` | not traced |
| Feint Artist | Neymar | two feints upgraded; two more swapped; 8 double touches played with the sole | feints NO (INF); sole motions RARELY, CONFIRMED | command 0x1A, `0x1407D9CFE`; command 0x18, `0x1407D994E` | sole asks 2/11/0/35 |
| Lurker | Inzaghi | a striker of a pair waiting by the box and starting runs | YES, CONFIRMED (answers) | two-forward partner (`T+0x8828` = 2), `0x1405948D0` | not traced |
| Storming Full Back | R. Carlos | full back overtaking the man with the ball | YES, CONFIRMED (answers) | full back behind the ball, `0x140641690` | not traced |
| Thunder Free Kick | R. Carlos | a free kick at goal | RARELY, CONFIRMED | the free kick at goal, `0x14080E9D0` | 0/0/2/1 |
| Joga Bonito | Ronaldinho | feints, further steps, traps, fall, long kick, free kick, penalty | YES, CONFIRMED (traps, further steps, kicks); four feints RARELY, turns and fall RARELY, sharp turn NO | per part, §3 | further steps 14/20/14/15, traps hundreds |
| Step Master | C. Ronaldo | two feints of his own, back trap, instep long kicks | YES for back trap and kicks (answers); feints NO (INF) | commands 0x1C/0x1D never sent, `0x1407D98A1` | feints 0/0/0/0 |
| Cut-in Touch | Romario | a double-touch cut to the side | RARELY, CONFIRMED | direction sector 13/14 or 3/4, `0x1407DAE4F` | asks 0/0/5/8 |
| Curl Master | Beckham | curled long kick, free kick run-up | YES, CONFIRMED | a curled long kick, `0x14071E570` | free kick motion asks 260/0/753/260 |
| Show Fall | Neymar | his way of going down | RARELY (never seen) | a fall inside the narrow branches, `0x1407BFBCB` | 0/0/0/0 |
| Sole Trap | Marcelo | high ball taken under the sole | YES, CONFIRMED | PES offering the sole motion, `0xF7A`, `0x140850629` | 624/714/580/458 |
| (Marcelo's turn) | Marcelo, Neymar | a standing sharp turn goes backwards beyond 112.5° | NO (INF) | command 0x1A, `0x1407DDF2F` | 0/0/0/0 |
| Roulette Touch | Iniesta | roulette on the first touch | YES, CONFIRMED | motion `0x10CE` offered and context byte `+0xDA`, `0x14085099D` | 793/766/763/774 |
| Chapeau Touch | Insigne | two flick-over motions on a flick trap | NO (INF) | a flick trap: trick 1 or 2, `0x1407A0220` | 0/0/0/0 |
| Sombrero Touch | Diego Souza | counts as having Sombrero in one trap choice | NO (INF) | trick 2, `0x14084D877` | 0/0/0/0 |
| Turning Lean | Figo | leaning while he turns | YES, CONFIRMED (answers) | none | not traced |
| Raw Strike | Baggio 2344 | his first touch has no error when another touched the ball last | YES, CONFIRMED (answers) | another man touched last, `0x14085EE66` | not traced |
| Box Crosser | Terry 2560 | throws himself in front of a shot in the box | the question YES, CONFIRMED; the dive OPEN (not counted) | a shot not yet struck, and a low block to the side in the box, `0x14072C080`, `0x140728831` | 2316/2555/2167/2580 |
| Eighth Move | Jefferson 43297 | a mark on his motions that nothing found reads | the question YES, CONFIRMED | none, `0x14074D41B` | 18110/10088/9071/8040 |
| Switch Turn | Valdivia 9612 | two turns of his own | RARELY, CONFIRMED | command 0x0C and a free motion, `0x1407DB017` | asks 0/0/5/8 |
| Nedved Drive | Nedved | his curled long kick | YES, CONFIRMED | motion 2380 picked | asks 49/38/66/29 |
| Outside Touch | van Persie 3582 | his short pass with the outside of the foot | YES, CONFIRMED | motion 2747, `0x14071E667` | 737/606/419/429 |
| Robben Drive | Robben 3997 | his instep long kick | RARELY (never seen) | the kick table giving motion 2401, `0x14071E667` | 0/0/0/0 |
| Star | (PES's stars) | the crowd greets him | RARELY, CONFIRMED (read) | a match level after extra time, `0x14045076A` | 0/0/0/0 |
| Celebration of NUMBER | 35 players | his goal celebration | YES, CONFIRMED (seen on film) | bit 18 of his flags clear, `0x14047826F` | asks 6/4/1/3 |

## 3. Card by card

Skill numbers are PES's bits (names as in [pes-re-carrier-ai](pes-re-carrier-ai.md)): 0 Scissors, 1 Flip Flap, 2 Roulette, 3 Sombrero, 4 Quick Touch, 10 Heel
Trick, 28 No Look Pass, 32 Sole Control. **Sector** is the order's direction against the man's facing, in steps (`0x1406EB100`). **Speed class** is
`0x1407D9210`: 0 while slow (about 11 km/h or less when running, INF for the unit), 1 or 2 when faster.

### All Out
`0x1406CBF70` (running pace) ← `0x1406B8340`, `0x1407824A0`, `0x140789DD0`, `0x1407D1E60`: the movement states, every man. The number is asked at
`0x1406CC71B`; he gets the top pace when the side's bytes `+0xB6E0` are clear and he is on the pitch (slot below 0x16). Ours is by hand in
[running](../../src/pes/running/README.md). Measured: top speed off the ball +0.55 km/h. **YES, CONFIRMED.**

### Sweeper Keeper
Every place is in the keeper's own computer code, which runs for both keepers: `0x1409DF7D0` (depth, ← `0x1409DC040`), `0x1409E0390` (depth, ← `0x1409DD470`,
`0x1409DE8C0`), `0x1421162C0` (coming out, ← `0x142115100` ← `0x142104C90`), `0x140585020` (clearing, ← `0x142112A50`), `0x142104C90` (staying out).
Conditions: coming out needs team byte `+0xB6DE` (`0x1421164C2`, what sets it OPEN); the second depth only with the ball at least 0.6 of half the pitch from
goal (`0x1409E0633`); clearing differs only when the nearest opponent needs 3.0 to 3.9 s (`0x14058629F`). Details: decode document, §7. **YES, CONFIRMED.**

### Feint Artist (three things)
1. **Feints 0x5B, 0x5C become 0x7F, 0x80**: `0x1407D9CFE`, `0x1407D9D64` in the gate. They come from command 0x1A (or kind 0x5B/0x5C given directly), only in
   speed class 0 (`0x1407D9CED`, `0x1407D9D53`). No computer source of command 0x1A was found, and neither the command nor the kinds came in four matches,
   nor in the 333 feint questions of the port document. **NO, INF.**
2. **Special move 1: kinds 0x61, 0x62 become 0x69, 0x6A**: `0x1407D994E`, `0x1407D99DB`. From command 0x18 (family 0 or 5, neither with a computer source),
   only within a distance of 4 and in sectors 7 to 10 (`0x1407D9957` to `0x1407D996A`). Never seen. **NO, INF.**
3. **Eight motions, double touches played with the sole** (list 0, only Neymar): asked for kind 0 at `0x1407DED4E` (in `0x1407DDD10`, the feint state) and at
   `0x1407E0ADB`. Any computer double touch of those eight motions gets it: motion 972 was asked in three of the four matches. **RARELY, CONFIRMED.**

### Lurker
The team computer's run and mate choosing, for every forward: may he start his run `0x1405A5B20` and waits by the box `0x1405948D0` (← `0x14059BA60`); passed
over by mate choosing `0x14054C400`, `0x1405571C0`, `0x140563040`, `0x1405DC350`; further places `0x1405F2060`, `0x14061ECE0`, `0x14061EF90`, `0x140663970`,
`0x14066A200`, `0x14066D250`, `0x14066DAD0`, `0x14095C580`, `0x1409600B0`, `0x1409834D0`, `0x140985790`, `0x1409889E0`, `0x14098EDA0`, `0x1409AE1E0`,
`0x1409CD3F0` (team tables `0x1425C3F00`, `0x1425C4080`, `0x1425C4200`, `0x1425C6318`, `0x142631BB0`). Most "waits up front" rules need him to be one of two
forwards; "may start his run" needs nothing. **YES, CONFIRMED.**

### Storming Full Back
`0x140641690` (← `0x140601580`, table `0x1425C6148`): may he overtake the carrier; the card drops two exceptions (carrier farther forward, team setting
`T+0xA508`). `0x140994090`, `0x140994C30` (table `0x1426369B0`): where he runs; no width limit of 6 m, no stop when he was last but one on the ball. **YES,
CONFIRMED.**

### Thunder Free Kick
`0x14080E9D0` ← `0x140816DB0` (`0x14081734C`) ← `0x1408101D0`; spin `0x14081C640` ← `0x1406E47A0` (its case at `0x1406E4C16`). The computer takes
free kicks by these same functions; only a free kick at goal is rare. **RARELY, CONFIRMED.**

### Joga Bonito
- **Further steps** after 0x35 to 0x3A (`0x1407DA269`): commands 0x08, 0x09, 0x0B; which step by speed class (`0x1407DA280`) and the strength of the motion
  state (`0x1407DA28E`). Asked 14 to 20 times a match. **YES, CONFIRMED.**
- **Feints 0x35, 0x36, 0x49, 0x4A → 0x4B, 0x4C, 0x4D, 0x4E** (`0x1407D9798` to `0x1407D9861`): commands 0x09 and 0x0A (§1), never sent in four matches. A
  computer man sends them only through the Scissors or style branch at `0x142130704`, with `+0x38` of 0 (`0x1421306EE`). **RARELY, INF.**
- **Turns 0x6D, 0x6E** (`0x1407DA873`, `0x1407DAB3B`): inside `0x1407DA3C0` (command 0x0C); angle under 33.75° and a speed between 10 and 25
  (`0x1407DA893` to `0x1407DA8B6`). `0x1407DA3C0` ran 16 to 26 times a match and never asked. **RARELY, INF.**
- **Sharp turn** (`0x1407DDFAC`): command 0x1A, as Marcelo's turn below. **NO, INF.**
- **Fall** (`0x1407AC95D`, motion `0x397`): the falling state `0x1407ABBF0` ran 10 to 38 times a match and never came to this branch. It needs facing within
  45° (`0x1407AC8DA`, `0x1407AC918`) and a speed above a floor (`0x1407AC8E3`, `0x1407AC8ED`). **RARELY, INF.**
- **Traps** `0x1408505B5` (shoulder rest), `0x140850899` (sole, with Marcelo), `0x140850BF7` (ball at most 7.8 m/s, `0x140850C57`): hundreds of asks a match.
  The take-down `0x14082E625` (ball in a narrow height and side window, `0x14082E5C3` to `0x14082E605`): 5, 0, 0 and 7. **YES, CONFIRMED.**
- **No-look flags** `0x140727040`; **motions** of long kick and free kick (lists 1, 2), asked every match; penalty (list 4), no penalty was taken.
  **YES, CONFIRMED.**

### Step Master
- Kinds 0x53/0x56 from command 0x1C, 0x54/0x55 from 0x1D; `0x1407D98A6` turns 0x54 into 0x94, `0x1407D98E5` turns 0x53 into 0x93. The computer would get
  these only through families 3 and 4 (`0x142136330`), in sectors 5/6 or 11/12 (`0x1407DC464`, table `0x1407DC5FC`); no family arrived in four matches.
  **NO, INF.**
- No-look flags `0x140727031`, `0x140823A65` (same as skill 28), back trap `0x14085068E` (motions `0xF77`/`0xF78`, not asked in these four), instep long
  kicks (list 3, 2390 and 2401, not asked in these four). Answered in the card matches. **YES, CONFIRMED** (answers).

### Cut-in Touch
Command 0x0C (computer: `0x14212CC20` for a man with Quick Touch or Fox in the Box beating an opponent 4 to 16 m away, `0x14212CCE3` to `0x14212CFF7`; also
`0x142136330`, `0x14212FE70`) → `0x1407DA3C0` → `0x1407DAE05`/`0x1407DB3F5`: only in sectors 13/14 (`0x1407DAE4F`) or 3/4 at the second place, and only if the
cut motion fits the space (`0x1407DAE9C` to `0x1407DAF88`). Asked in seeds 13 and 14 only (5 and 8). **RARELY, CONFIRMED.**

### Switch Turn
The same function, right behind the cut: `0x1407DB017`, `0x1407DB60D`. Command 0x0C, and a turn motion free and fitting (`0x1407DB031` to `0x1407DB099`).
Asked in seeds 13 and 14 only (5 and 8). **RARELY, CONFIRMED.**

### Curl Master
`0x14071E570` (the clip of a long kick, called from the kick states `0x1425E2358` and `0x140824CE0`): Beckham's numbers give the 2002 clip for curled long
kicks with flag 0 (`0x14071E606` to `0x14071E62E`), else his list entries (curled kick, free kick idle and run-up, lists 1 and 2). Automatic. **YES,
CONFIRMED.**

### Nedved Drive, Outside Touch, Robben Drive
His motion instead of PES's, `0x1406B3560(lists, number, motion, list)`. Nedved (990): list 1, motion 2380. Outside Touch (van Persie 3582) and Robben (3997): list 3, asked
only at `0x14071E667`, and only if the motion table marks the clip as having variants (`0x1406B2080`, `0x14071E63F`). Ours tries Curl Master, Joga Bonito,
Step Master, Feint Artist and Nedved first, and takes the first that changes the motion. Nedved and Outside: **YES, CONFIRMED.** Robben, motion 2401 → 2409:
list 3 was asked with motions 2365, 2398, 2408, 2520 and 2747, never 2401, and no card answer in sixteen matches. Nothing in it is a pad's; how often the
kick table gives 2401 was not read. **RARELY (never seen), OPEN.**

### Show Fall (special move 17)
Three places: `0x1407AC9B2` (the fall of Joga Bonito above; Joga is asked first), `0x1407BFC15` (another fall, only below 3.5 (`0x1407BFBCB`), `0x1407BF870`
← `0x1407AF9B0`, `0x1407B2450`), both then taken 70 times in 100 (`0x1406EBF30`, `0x1407AC9C3`, `0x1407BFC26`); and `0x1407DC6BB`, the motion of kinds 0x45,
0x46 (command 0x23, never sent) and 0x5D (`0x1407DADD4`, command 0x0C very slow). Special 17 was never asked: the first fall function ran 10 to 38 times a
match, the second 5 to 26 times, and `0x1407DC650` not once. **RARELY (never seen)**: the two falls are a computer man's too; which of their conditions fails
was not measured (OPEN).

### Sole Trap, Roulette Touch
`0x14084F990`, "may he do this motion" while receiving a ball; motions `0xF7A` (sole) and `0x10CE` (roulette). Without the card: sole needs Sole Control and
a ball of 11.1 m/s or more or No Look Pass (`0x1408508D1` to `0x140850929`); roulette Roulette and Quick Touch (`0x1408509D8` to `0x1408509FC`). Automatic.
**YES, CONFIRMED.**

### Marcelo's turn (part of Sole Trap)
`0x1407DDD10` at `0x1407DDF2F`: only for command 0x1A or kinds 0x5B, 0x5C, 0x7F, 0x80 given directly; then, in speed class 0 (`0x1407DE010`) and with the
direction more than 112.5° off (`0x1407DE01F`), the sector becomes 0x11 (backwards) for Marcelo, Neymar, Ronaldinho and `test_personal_feint` instead of 9.
No computer source of command 0x1A. **NO, INF.**

### The trap state and the flick trap (Chapeau, Sombrero)
`0x1425E1ED0` is state `0x4C` of the table `0x1406D9040` fills, and **computer players are in it all the time**: seed 7, its methods `0x140797CD0` 5,093 and
`0x1407999F0` 12,131 calls; its Raw Strike branch (`0x14079DD40`) 2,637. What they do not do is ask for a flick trap. Both cards sit behind one query object
(class `0x1425F1A30`), built only at `0x14079A341` and `0x1407A09F4`, and in seed 7 neither was built (`0x140799DB0`, `0x14079A310`: 0 calls):

- `0x1407A01C0` switches on the trap's **trick** number (`0x1407A01DF`): only 1 and 2 go to `0x14079A310`. In 12,131 calls it was 0 (12,105) or 4 (26).
- `0x1407A0410` ran 2,670 times and never passed to the query (gates `0x1407A04CB`, `0x1407A09AB`; which one held is OPEN).

The trick is `player+0x748`, written from `0x1409F8A50` (`0x1409F4AE2`). A trick asked by a computer's order (`order+0x5C`, `0x1409F918B`) of 1 or 2 is
**turned into 3** (`0x1409F9196` to `0x1409F91A4`), which goes elsewhere (`0x14079B3D0`). 1 and 2 otherwise come from `0x140A75BE0` (`0x1409F91A9`,
`0x1409F9527`), which reads a history at `+0x3F4`; INF a pad's stick flicks.

### Chapeau Touch
The query's test `0x140851580`: motions 0xB1E, 0xB1F, 0xB21, 0xB23, 0xB27, 0xB29, 0xB2A, 0xB2D, 0xB2E of sub-kind 0x1075/0x1076 (`0x14085163C`); a man
without Heel Trick is asked about Insigne (`0x14085168A`). It passes anyway when byte `+0xF2` is set (`0x1408516A2`). **NO, INF**: needs a flick trap.

### Sombrero Touch
`0x14084D7F0` ← `0x140799DB0`: the card is read only for trick 2, 3 or 4 (`0x14084D877` to `0x14084D88F`) and a man without Sombrero (`0x14084D916`).
**NO, INF**: needs trick 2 through `0x1407A01C0`, or the other path's gates.

### Turning Lean
`0x1406F0590`, `0x1406F4E80`, `0x1406F6450` (posture, ← `0x1406EDCE0`, `0x1406F6790`): his own lean angles for motion kinds 4, 5, 7 to 10 and 0x12. Every man
who turns. **YES, CONFIRMED.**

### Raw Strike, Box Crosser, Eighth Move
- Raw Strike: `0x14085E3C0` ← `0x14079BD10` ← the trap state: where the ball goes on a first touch. When `0x140848980` says no (`0x14085EE13`), every man's touch
  is spoilt by `0x1408614C0` ([trap_error](../../src/pes/trap_error/README.md)): to one side, up, too far. The jump at `0x14085EE6E` leaves that call out for him,
  unless the ball's last toucher (`+0x290C`, set by `0x140872C10`) is himself. It has nothing to do with a kick: the earlier reading, a correction of the aim, was wrong.
  **YES, CONFIRMED.**
- Box Crosser: `0x14072C080` in `0x14072BAE0` ← `0x140729880`, `0x14072C200` (table `0x1425DEF38`): not a cross but the **block of a shot**. The mark (`+0x43`) is set
  when the opponent's action is 10, SHOOT, or of a kind that counts as one, and the ball is not struck yet (`+0x24` = 5), the place of the block lies in the box
  (`+0x40`), and `0x1407293F0` allows him to go to ground (`+0x41`). Read at `0x14072866B` and `0x140728831` in the choice of the motion `0x140728420`: for a low
  ball to the side it takes row 0x129, which PES calls `blockside_3_0_y02_fishdive` (names at `0x1434997F0`). The question is asked in every block, **CONFIRMED**;
  how often a computer man then dives was not counted, **OPEN**.
- Eighth Move: `0x14074D41B` in `0x14074D000` ← `0x140769FE0` (motion request of the first touch and its neighbours): flag 0x20 of the request's second byte, no
  condition. **YES, CONFIRMED.** A scan of `0x140738000` to `0x1407A0000` and `0x140810000` to `0x140830000` for reads of that bit found none; the other bits of the
  byte are read. Reads elsewhere would escape it.

### Star
`0x14048A76C` in `0x14048A580` ← `0x14048A9A0`/`0x14048AFE0` ← `0x14048B070` or `0x14048AD20`. All of them hang on the event switch `0x14044A180`, events
`0x29` (`0x1404A51B0`), `0x2B` (`0x1404A3EB0`), `0x2E` (`0x1404A3D00`) and `0x2F` (`0x1404A5370`). These are steps of the match's programme (`0x14044C880`,
the step list at `+0x878`). Event `0x29` is put there by the period-end builder `0x1404505D0` **only when the match info's period is 8** (`0x14045076A`,
`0x140450795`): extra time is over and the match still level. The other steps are queued by the scripts that follow it (`0x1404A5256`, `0x1404A4DEC`), INF
the penalty shoot-out's presentation; no other constant store of `0x2B` to `0x2F` into the list was found. So it is not a matter of who plays: **RARELY,
CONFIRMED for event `0x29`**, only a match that goes to penalties. None of the four did: `0x14044A180` ran 0 times in seed 7. Within the event, the side's
best man of stat 82 or more is taken without asking a number (`0x14048A6D4`), so only men before him are asked.

### Celebration of NUMBER
`0x140478190` asks the scorer's number at `0x14047826F` and `0x1404782DB` when bit 18 of his flags is clear, and uses it only for the scene table. Seen on film.
**YES, CONFIRMED.**

## 4. The runs, and what stays open

[card_trace.py](../../tools/dev/card_trace.py) counts under gdb what reaches the functions above, nothing rebuilt and no card given. It ran on four matches
(28-12-26, about 16 minutes each); a second script of the same kind counted the trap state's and the crowd cue's upper functions in seed 7. `STATE` is the
loaded state headless matches start from:

```
TRACE_OUT=cards-7.txt TRACE_ERR=cards-7.err nice -n 19 gdb -batch -nx -x tools/dev/card_trace.py \
  --args build/apps/pes_match_emulate STATE "$PES_EXE" "$PES21_ROOT" --home 757 --away 721 --seed 7 --one-match
```

Open:

1. Show Fall: which condition of the two falls (`0x1407AC892` to `0x1407AC918`, `0x1407BFBCB`) kept special move 17 from being asked.
2. Robben Drive: when the kick table gives motion 2401.
3. Chapeau and Sombrero Touch: which gate of `0x1407A0410` holds, and that `0x140A75BE0`'s history is a pad's only (INF now).
4. Joga Bonito's feints, turns and fall: how often the named branches come in longer or other matches.
5. Star's ask was seen in a penalty shoot-out on 30-12-26 (`docs/ports/pes-port-PlayerSkills.md`).
