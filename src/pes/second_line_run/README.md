# The second-line run

PES's late run by a midfielder coming from behind the front men (action `0x1D`), one of the runs the [manager](../runs/README.md) offers. Written by hand
but for where a man can get to (`0x1405A3080`); the searches it asks for particular cases are [second_line_search](../second_line_search/README.md).

## Who may make one (`0x14060EBF0`)

(PES asks a switch of its own first, `0x140CA1A50`, which always answers yes in the finished game. The match's level takes second-line runs away in the
[manager](../runs/README.md)'s limits, table `0x142645A40` row `0x0E`: at level 0 our matches never ask.)

Not until the ball has been won and the sides have settled for 3 s, and not with the ball more than 5.5 m on our own side of halfway (15.5 m when
our man on the ball has a certain grade above 0: `0x140A50250`, his record `+0xE4`, OPEN which). A set piece of its own (`0x140611CE0`) answers for everyone. Then four special cases
(`0x140611140`, `0x14060FE20`, `0x140610A30`, `0x1406121E0`): the first that applies is the whole answer. Otherwise, nobody may if one of ours is
already on such a run, or five of us are within 7 m of the deeper line, or our man on the ball faces away from the goal behind our own line.

Then, man by man:

- only midfielders: central, side and attacking;
- the team allows him to run, or he is a Hole Player and the man on the ball has that grade; never an Orchestrator;
- close behind the ball and near the front of the analysis' queue (levels up to 3), much of what follows is excused;
- not within 3 s of his last run past their line, not before his own wait is over, not while supporting a pass for too short a time;
- within a distance behind the ball and across from it (10 m across when the side is crowded), and in front of nobody's shadow;
- not already beyond the point short of their line, not too far ahead of the ball, not squeezed between the two lines;
- not too many opponents in the corridor ahead of him, not more than two of ours already ahead;
- not smothered by a marker within 6 m who leaves his post;
- not heading for their goal from a place where he would have to (`0x140A4C9A0`), and `0x14060CA60` agrees.

## Where to (`0x14060C390`)

A man named by the special cases goes to the spot noted for him: the first of them on along his line as far as their line, the others straight to
it. In the set-up, 4 m beside the ball on his own side. Else the point the search finds near their line at his height across; where it finds none,
or (unless he is a Hole Player and the man on the ball has the grade) the spot is in somebody's way (`0x1405A3080`), he is given no place.

## What it is worth (`0x14060D210`)

Nothing without a place. Nothing unless `0x14060CB50` approves it, except a Hole Player with such a man on the ball, the set-up and one named man. Else the analysis'
measure for him by his rank, plus 14 if a playing style of his runs this run.

## When it stops (`0x1406118E0`)

A hand on the pad; the ball is his; he takes a pass while a chain of passes is running. Else it lasts at least a second, then the rule shared with
other runs (`0x140688C00`) decides.

## Proof

- `pes_match_check`, 0 differ: 711-701 seed 5 level 5, 702-732 seed 7 level 2 with `--freehand 1` and nonsense formations, 701-702 seed 3 level 5 and
  level 3 (first 9000 frames of each). Real calls: mask about 2100 to 2200 a match; place and worth 1 or 2; stop 28 to 72 where a run happened.
- Every line ran in a comparison (gcov), with a harness, not kept in the tree, making up the searches' answers and the situation (over 160000 calls of
  each of the four a match): 0 differ. Untaken is only the guard for a player number past the 22nd when a run stops.
- Whole matches in every byte of every frame, `pes_match` against one built from d7411eacb: 711-701 seed 5 (51611 frames) and 701-702 seed 3 (43376
  frames). Only the frame's computing time (`+0x2115c`) differs, as it does between two runs of the baseline.
