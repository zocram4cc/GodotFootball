# The counter run

PES's run on the break (action `0x1F`), one of the runs the [manager](../runs/README.md) offers, written by hand but for the two searches that name a
particular man for it (`0x14060BDD0`, `0x14060B590`). It has no place of its own to run to.

## Who may make one (`0x14060AB00`)

(PES asks a switch of its own first, `0x140CA1A50`, which always answers yes in the finished game. The match's level takes counter runs away in the
[manager](../runs/README.md)'s limits, not here: they come from Professional on.)

The two searches first. Then, only while the team's flag `+0xB6E0` is set, the team has the ball and `0x1405938A0` lets the run be:

- nothing more if too many are setting off at once already: 2 at attack level 0 up to 6 at level 4;
- men in the analysis' order, not the goalkeeper, a centre-back or a full back;
- not deeper in the queue than rank 4 (levels 0 and 1) or 6, 7 with flag `+0xB6EA`, unless well placed ahead of the ball;
- **the wait after winning the ball**: a man sets off only so many frames after it: a third of a second for an ability (gifts `+0x14`, OPEN which) of
  40 or less, falling to none at 99;
- not past the pitch's far line, not too far up or too near others, no shadow of an opponent in the way, not beyond the line of `spaceRun.o`;
- **no two close together**: of two runners within 3 m along the pitch (up to 9 m at the other side's line) and 12 m across, the one worth less
  is struck out;
- once the ball is 5 m past the middle, not out wide and far across from the ball (45 m early, 15 m far up).

## What it is worth (`0x14060A8D0`)

A man the searches named: 200. Else the analysis' measure for him by his rank, plus 8 for every role up to the central midfielders, times 1.3 if a
playing style of his runs this run, times 1.2 if he is on the side of the pitch the team attacks down (its Attacking Area).

## When it stops (`0x14060B410`)

A hand on the pad; the ball is his; he takes a pass under the same condition as the chance run. Else it lasts at least 0.2 s, then the rule shared
with other runs (`0x140688C00`) decides, or he is too near the goal line.

## Proof

- `pes_match_check`, 0 differ: 711-701 seed 5, 701-702 seed 3 and 702-732 seed 7 with `--freehand 1` and nonsense formations (first 9000 frames of
  each). Mask 1681, 2171 and 1466 calls; worth 19013, 24844 and 16568; stop 250 in the second (matches do not ask it in the others).
- Every line ran in a comparison (gcov), with a harness, not kept in the tree, making up the searches' answers and the situation: 0 differ. Untaken
  is only the guard for a player number past the 22nd.
- Whole matches in every byte of every frame, `pes_match` against one built from the OldPes commit this is based on (`8be2cd8cf`): 711-701 seed 5
  (51398 frames) and 701-702 seed 3 (45336 frames). Only the frame's computing time (`+0x2115c`) and the commit in `MatchDebug` differ.
