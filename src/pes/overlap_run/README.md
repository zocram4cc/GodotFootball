# The overlap

The rules are in `overlap.cpp`, their numbers in `numbers.hpp`, and `pes_adapter.cpp` alone reads PES.

PES's run by a full back or wide man round the man on the ball (action `0x27`), one of the runs the [manager](../runs/README.md) offers. Written by hand
with the searches it asks.

## Who goes (`0x140601580`)

In play (or at a throw-in about to be taken), with the ball ours and our side's man on it; not if as many are already overlapping as the limit allows,
nor while the man on the ball is past the box line, nor while he stands facing back with a certain kind of body (position class 4). The team's men are
asked in order and **the first who passes goes, one at a time**:

- free for it (the priority gate), not a man passing and supporting;
- fit to set off (`0x140641690`, below);
- he is the man the team names as its overlapper (`+0x8D40`);
- wider than the man on the ball, he must be roughly behind the way the ball would go: within 120 degrees (130 at a throw-in, 180 with playing style
  bit 16);
- the man on the ball, if he is the wider one and out wide, must not be turned back (`0x140641F80`);
- not within 10 m of him with his back turned to where the team attacks, and nothing that would stop him at once (below).

He is told to go **inside** rather than outside when the man on the ball is by the touchline, wider than he is, with an opponent just that way.

## Fit to set off (`0x140641690`)

Only a **full back, side midfielder or winger**, not the side's man for the ball, not down. The attack level says how far up the man on the ball must be:
never at level 0; within 10 m of the box at level 1; past halfway and near their line at levels 2 and 3. Then: not ahead of the man on the ball (but
Roberto Carlos, or a Storming Full-back, may), within 28 m of him across (20 m for the
False Full-backs' man), outside the width of the box, no mate already where he would go, and not two opponents goal side of him on his side of the pitch.
Roberto Carlos, or a Storming Full-back, may), within 23 m of him across (15 m for a marked man), outside the width of the box, no mate already
where he would go, and not two opponents goal side of him on his side of the pitch.

## Must he stop (`0x140640CC0`)

Not while the coach's instruction keeps him. Otherwise he stops when the play is dead, the ball is lost, he takes a pass or is down, he has slowed to
nothing with the ball near, he is by the corner of the box with the ball wide, past their line or the goal line, too far ahead of the man on the ball
(20 m), the man on the ball turns away or drives at the box himself, or a mate is already where he is going.

## When it stops (`0x1406013D0`)

Out of the team's chosen lane (`+0xB824`): only the tests above. In it, while nothing holds him, he also stops if he may no longer take part, if
`0x140A4C9A0` says no, or if he has slowed below a jog.

One more search is asked of the choice, `0x1406420B0`: it answers no whatever it finds, and is left out.

## Proof

- `pes_match_check`, 0 differ, stock values: 711-701 seed 5 level 5, 701-702 seed 3 level 0, 702-732 seed 7 level 2 with `--freehand 1` and nonsense
  formations, 701-702 seed 3 level 5 and level 3. Real choices 1586 to 2221 a match; the stop is asked only where a run happened (366 in the second).
- Every line ran in a comparison (gcov), with a harness, not kept in the tree, making up the other functions' answers and the situation: over 17000
  choices, 4700 tests of fitness and 3000 to 4400 of each other function a match, 0 differ.
- Whole matches in every byte of every frame, stock values, level 5, `pes_match` against one built from 12f868880: 711-701 seed 5 (45727 frames) and
  701-702 seed 3 (38821 frames). Only the frame's computing time (`+0x2115c`) and the commit in `MatchDebug` differ.
