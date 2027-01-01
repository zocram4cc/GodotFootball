# The goal-get run

PES's run to get on the end of the ball in front of goal (action `0x2A`). Unlike the other runs it does not offer men to the
[manager](../runs/README.md): it sets them off itself. Written by hand.

## Who sets off (`0x14061F110`)

Only in play, with the ball ours, and a carrier whose body is doing one of three things (his motion record's byte `+1` is 10, 33 or 54; OPEN what
these are) or a latest ball event of kind 5. Nothing while one of ours is already on such a run.

**Inzaghi, or anyone with the [Lurker](../player_skills/README.md) skill**, goes first and alone (`0x14061EF90`), where his side's setting for him
(`+0x8828`, OPEN what) is 2.

With the carrier's body at 33 or 54 (a short while after the ball event of kind 5 or 6: between a twelfth and a sixth of a second), up to two of
the three best placed go. Otherwise one: the first of the three best placed (the analysis' ranking) who passes

- on the pitch, not the carrier, not busy with a run that counts for more, and with room: the nearest opponent between 7 m and 28 m;
- some frames after a man was first wanted, up to a second for a slow one (an ability, gifts `+0x14`, OPEN which: none at 99);
- not beyond 3 m from the goal line;
- his way (`0x140439F90`) within 35 degrees of the direction opposite the ball's line to their goal;
- not in the wedge between the ball and the two posts, nor, near the middle, in the way of a shot (`0x140A53DA0`);
- not there far too early for the ball: where the ball's way crosses his way to their goal, he would not arrive before it by more than half a
  second, nor does the ball pass within 3 m of him.

## When he stops (`0x14061E810`)

Play has stopped, or the ball is lost, or an opponent is within 7 m, or the ball test above fails. Else it lasts half a second, then only while the
ball is still on its way (the carrier's body at 10, or a kind 5 event), for two seconds; after that only for his side's man for the ball.

## Proof

- `pes_match_check`, 0 differ: 711-701 seed 5 level 5, 701-702 seed 3 level 0, 701-702 seed 3 level 5, level 3, and 702-732 seed 7 level 2 with
  `--freehand 1` and nonsense formations (first 9000 frames of each): choose 2080 to 2221 calls a match, stop 14 to 42 (none in the 702-732 one).
- Every line ran in a comparison (gcov), with a harness, not kept in the tree, making up the other functions' answers and the situation: over 200000
  choices and 200000 stops a match, 0 differ. Untaken are only guards for a side or a player number PES cannot have, and the fold of an angle already
  folded.
- Whole matches in every byte of every frame, `pes_match` against one built from b6f5c5c11: 711-701 seed 5 (51611 frames) and 701-702 seed 3 (43376
  frames). Only the frame's computing time (`+0x2115c`) differs.
- The first version left out the third argument of `0x140A40110` (the team's block): the comparison did not see it and the whole match stopped on it.

`lurker_adapter.cpp`: 0x14061EF90 by hand. UNPROVEN: not built, not compared.
