# What ends a run without the ball

PES's chance, counter, second-line and line-break runs share one test of whether a man's run is over (`0x140688C00`), asked each time his run is
looked at, after each run's own first checks and minimum time (for the chance run see [its own README](../chance_run/README.md)). This module is that
test by hand. It decides in this order; the rules of its own that it asks are in [stop_first](../stop_first/README.md), [stop_second](../stop_second/README.md), [stop_list](../stop_list/README.md) and their neighbours.

In short: a run ends when the ball is coming to him, when he is out of where it can go (beyond the line, too deep, too far behind the ball), when the
man on the ball has turned from him or cannot reach him, or when another man does the same job. It goes on while the man on the ball is about to play
him, or is free and he is open for it.

Verdicts: the order, the conditions written out here and every number are **CONFIRMED** (read from the code of the plain exe, and the module compared
with PES call by call). What one of PES's sub-rules is *for* is **INF**: its words below say what its code tests, read once, not checked in play.
Flags and codes whose writer was not found are **OPEN**.

## In PES's order

The run ends (**over**) or goes on (**on**) at the first line that holds.

| # | the man, the moment | verdict of the run | where |
|---|---|---|---|
| 1 | not open play (play state not 1, and not the restart step 2) | over | `0x140688C2B` |
| 2 | his side does not have the ball | over | `0x140688CA2` |
| 3 | he has the ball, or is taking a pass (order 5) | over | `0x140688CDB` |
| 4 | his keeper has the ball in his hands and is not punting or throwing it (unless the coach's word for him, `+0xB748`, is 2 or his order's kind 7) | over | `0x140688D2E` |
| 5 | think state 1, within 1 m of where his formation wants him, more than 1.5 m beyond the line (not a pull-away run) | over | `0x140688E36` |
| 6 | more than 2.5 m past the goal-area line (49.56 m from halfway) | over | `0x140688EB6` |
| 7 | the ball's last event is a pass or shot to him: a through ball (kind 2, or kind 3 of sub-kind 3 or 4) keeps him on for a third of a second, any other ends at once | on, then over | `0x140688EE7` |
| 8 | the man on the ball is about to play him (`0x1405A7FE0`), or to hit a long ball to him (`0x1405A7BE0`) | on | `0x140688F9A` |
| 9 | the man on the ball is past the first 0.15 s of a kick, or has struck it, and it goes to him (`0x1405A7D10`) | over | `0x140688FCB` |
| 10 | the man on the ball has him as pass target and his kick is struck or within 0.15 s of it | on | `0x140689040` |
| 11 | he is no more than 0.7 m beyond the offside line and within 0.3 s of a tick his think noted (`+0x14A8`, OPEN) | on | `0x1406890D0` |
| 12 | he is at the goal-area line (`0x14068F600`). (PES also asks whether another man already runs to the same depth, `0x14068BD90`, but its loop skips every turn, so that never ends a run) | over | `0x14068914E` |
| 13 | a ball event of kind 4 by the other side, he more than 3.9 m from the ball (kind: INF a clearance) | over | `0x140689184` |

From here `held` means his order holds him to the run: the order's flag `+0x30` (OPEN) and the coach has a word for him, or think state 6, or order kind 10.

| # | | | where |
|---|---|---|---|
| 14 | not held, and no longer needed near the ball by his side (`0x140596240`) | over | `0x1406892CE` |
| 15 | bit 21 of his motion's flags (INF) | on | `0x1406892F0` |
| 16 | farther than 40 m from the ball, plus 15 if held, else up to 10 more the nearer he is level with it (within 4 to 10 m lengthwise), and the ball not more than 8 m ahead of him (counter run: 13 m) | over | `0x140689311` |
| 17 | a pass of the last second gone short behind him (`0x140692810`, not counter), stopping short of him (`0x140692A00`), or long while he is not running on to it (`0x140692580`, not counter) | over | `0x140689366` |
| | (an opponent, not the keeper, 2.5 m or more from the ball can cut a ball of 75 km/h to his place: noted for later rules, `0x14069CD40`) | | `0x1406893E0` |
| 18 | more than 2 s into the run, not free near the ball (`0x14068A730`), not open before goal (`0x14068A8C0`), not counter, not held, no cross on its way (`0x1405A4B90`); the man on the ball, moving and facing, turned more than 130° from him, he more than 13 m from the ball: and the man on the ball is pressed (a cone of 70°, 6.5 m, `0x140A4E720`) or he is over 34 m away | over | `0x1406894F6` |
| 19 | not held, more than 1 s in, not counter, 17 m or more from the ball and 15 m across, not more than 5 m behind it, the man on the ball not free (`0x1405A4F40`), not a second-line run; unless he is near the man on the ball's way (three cases of 45°/80°/24 m, a channel ahead of the ball, the same side) the man on the ball is turned from him by more than 95° (up to 130° near), he does not run beside him (`0x140694D10`), and he is 10 m short of the offside line or his place is more than 80° behind the man on the ball | over | `0x140689696` |
| 20 | not held: the man on the ball turned away right behind him (`0x14068DBA0`), they go different ways (`0x14068DE30`), or the man on the ball turns back (`0x14068E300`); or, not counter, more than 43 m across from the ball | over | `0x140689B1E` |
| 21 | beyond the line by the margin, 1.5 m, or 0.7 m after 0.8 s: the offside line, or, while his side's man is at the ball or can be within 3 s, the ball or receiver if farther (not pull-away; not a second-line, chance or counter run with think state 2) | over | `0x140689BA3` |
| 22 | he is down or hurt (`0x140A53460`) | over | `0x140689CB4` |
| 23 | more than 4 s in, not free and not open (as 18), no more than 2.5 m short of the line: the man on the ball faces away from him by more than 70° (up to 170° within 15 m) | over | `0x140689CC1` |
| 24 | counter run in its first 5 s with no team-mate within 7.5 m and 70° of his way who can take part (`0x1405A4830`): the next rule is skipped. Else, not held, not in think state 5, 14, 17, 18, 21 or 25, not short by 8 m on an order of kind 8, order byte `+0x37` clear, and no way for the ball to his place (`0x1405A40A0`) | over | `0x140689E5F` |
| 25 | the pass to him would be cut out (`0x1405A1CC0`) | over | `0x14068A00B` |
| 26 | not counter: the man on the ball is in a passing motion, within 0.1 s of the strike, asking for that motion to him | over | `0x14068A01D` |

Then PES's last list, in order (all written here by hand, [stop_list](../stop_list/README.md); `reasons.cpp`; "n" = not when held, "c" = not in a counter run, "C" = only in one, and the age from which it is asked):
The words are short labels; each rule's tests are in stop_list.

`0x140694320` men are missing for the cross · `0x14068EFC0` (c) straight beyond the ball towards goal · `0x14068E900` (nc) the man on the ball looks elsewhere ·
`0x14068EC50` (nc) an opponent runs with him · `0x14068D920` (3 s) another man is the nearer choice · `0x14068B1A0` (n, 0.5 s) a team-mate crowds
him · `0x14068B070` (n) next to the ball out wide · `0x140692C50` (n) the pass goes away across · `0x14068B920` (n) the ball is level with him ·
`0x140691EF0` (n) in the way to goal · `0x140692FE0` (nc, 2 s) the way from the ball is shut · `0x140690B90` wide of a ball in the middle ·
`0x140690630` (n) on the wrong side for the cross · `0x140690400` (n) his place is wider than the ball · `0x140690CF0` standing still in cover ·
`0x140694650` open for the square pass · `0x140693A20` (n) covered ahead of the ball · `0x140693730` waited behind a shut way ·
`0x14068B6E0` (n) out wide when the ball is reached · `0x14068C680` (nC) another counter runner has it · `0x14068E660` (n) the man on the ball sprints away from him ·
`0x14068B440` (n) waited too long shut off · `0x14068C050` (n) too far from the ball (never holds) · `0x140693340` (n) no cross can reach him ·
`0x140692EA0` (n) running wide of the box · `0x140694BC0` (1 s) tiki-taka calls him back · `0x140691A80` (n) the second-line run is spent ·
`0x140691D10` (n) the second-line run is past the line · `0x14068FA10` (n, 1 s) not needed for the cross · `0x14068D0B0` no cross is coming ·
`0x140691300` (n) another chance runner has it · `0x140690960` (n) the chance run is too late · `0x14068AEB0` (n, 2 s) he is there before the pass.

Then, by think state:

| | | where |
|---|---|---|
| 0x12 or 0x15: another serves as well (`0x140691660`), he is within 10 m of the goal line, more than 18 m across from the ball, another chance run on his side (`0x14068FD90`) or a nearer one (`0x14068FF00`) | over | `0x14068A447` |
| 0x14: farther across than the ball (unless his order's kind is 0x13), or within 7 m of the touchline | over | `0x14068A4F1` |

And at the end: not held, his place off the cross (`0x14068AC40`), no angle to be found (`0x1406900A0`) or he is covered out wide
(`0x140693EF0`); a team-mate stands between (`0x14068C1A0`), he is in the same channel as the ball (`0x14068D730`), his place is across the goal
(`0x14068FC70`), the overlap takes the room (`0x14068CDE0`), too close and beyond the ball (`0x14068CC40`), another has just played it
(`0x14068BAA0`), the run to the back post is over (`0x1406910C0`); an order of kind 1 with the ball past him. Else the run goes on.

## Offside

The older notes said no run stop test reads the offside line. It does: rules 11, 19, 21, 23 and several of PES's sub-rules compare him with the
referee's line of the other team (`analysis + 0x44 + 0x14 × team`, through `0x140A4C9A0` and `0x1405951B0`).

## Proof

Against PES's translated `0x140688C00`. The level runs and whole matches are of commit `bb0512c3a`, the faked situations and the line counts of
`52f8fc7ba`; the merge between them changed nothing in this module, and the later commit is this text.

- `pes_match_check`, 0 differ. `--level 5`: 711-701 seed 5 (2008 calls), 701-702 seed 3 (1774), 702-732 seed 7 with `--freehand 1` (1596);
  `--level 2`: 701-702 seed 3 (1522). At `--level 0` no run asked the rule.
- **PES's 67 rules faked** in made-up situations (a harness, not kept in the tree): in each situation a draw says which rules answer yes (mostly none
  or one, sometimes several; for "is he still needed" the usual answer is yes), and both sides ask the same fake, which keeps every question with its
  arguments. 264,000 situations in four matches: 0 answers differ and **0 sequences of questions differ**, so each rule is asked in PES's place, in
  PES's order, with PES's arguments. Ours leaves out no question PES asks.
- **Every one of the 67 was the deciding yes** (with that rule answering no, the call would have answered otherwise), at least 5 times; all but two
  at least 20 times (the man on the ball is free: 8; he runs beside the man on the ball: 5).
- Every line of the module ran in a comparison (gcov).
- Whole matches in every byte of every frame, `pes_match` with this module against the same tree with PES's own rule, `--level 5`: 711-701 seed 5
  (35,772 frames) and 701-702 seed 3 (62,397). Only the frame's computing time (`+0x2115c`) and the commit in `MatchDebug` differ.
