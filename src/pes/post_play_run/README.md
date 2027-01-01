# The post play

The rules are in `post_play.cpp`, their numbers in `numbers.hpp`, and `pes_adapter.cpp` alone reads PES.

PES's run (action `0x2B`) of a forward who shows for the ball, one of the runs the [manager](../runs/README.md) offers. Written by hand with the
searches it asks. It is three runs under one action: **lay it off**, **cut-back** and **long ball**; the run keeps which one each man got (`+0xE5`).

## Who may (`0x140620590`)

In play with the ball ours, our man on it (or, when PES names none, the analysis' man on the ball, still near it). Offered to every man with the
playing style Fox in the Box or Post Player. While our man on the ball is graded above 0 (`0x140A50250`, OPEN which grade) and is no Classic No. 10,
Anchor Man or Playmaker and of a certain role, the front men (role 7 up) within 14 m along and 20 m across of the ball are offered too.

## The worth (`0x14061F940`)

The cut-back is asked first, then the long ball, then the lay-off. The worth of a man who passes is `10000 − d²` to the man on the ball: the nearest goes.

## Cut-back (`0x140620CA0`)

Our man on the ball carries it within 10 m of the box line, outside the goal area's width but at most 10 m outside, moving and looking towards the
touchline on his side. The man is central (within 15 m), on the near side not wider than the man on the ball, near the box, and has room.

## Long ball (`0x1406210E0`)

The man on the ball carries it from 25 m behind halfway to 5 m past it, wide (12 m or more), facing up the pitch. The striker (role 9) with two
abilities high enough (`0x28` at 85, `0x31` at 185), 15 m or more past halfway and further up, 20 to 47 m from him.

## Lay-off (`0x14061FA40`)

Not while a pass to him is fresh or just after his last. The ball 3 m behind him (unless the grade above is on), his marker in front of him, just behind
on the ball's line, or level and close; not sprinting forward; the ball 6 to 20 m away. No opponent in the cones on the way from the passer to him, in
the lane, past his marker or goal side of the pass.

## Must he stop (`0x140620900`)

After 3.5 s, or when the play is dead or the man on the ball is gone. The cut-back stops when the ball is 20 m off or moves to the goal; the long ball
at 40 m; the lay-off when the ball has gone past him, or his marker has left him without his holding another off. Otherwise he stays while the pass is
meant for him or the ball is within 4 m; after a second he stops if the passer looks away (110 degrees).

## Proof

- `pes_match_check`, 0 differ, stock values: 711-701 seed 5 level 5, 701-702 seed 3 level 0, 702-732 seed 7 level 2 with `--freehand 1` and nonsense
  formations, 701-702 seed 3 level 5.
- Every line ran in a comparison (gcov), with a harness, not kept in the tree, making up the other functions' answers and the situation.
- Whole matches: **not run** (ended by the hour). Playing styles got their names after the proof run (names only).
