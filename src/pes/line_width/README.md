# The width of the lines

How far apart the outer men of the back line, the midfield and the forwards stand, and how far a line moves over to the ball's side. PES's own rules,
written by hand in place of the translated functions.

| file | holds |
|---|---|
| `numbers.hpp` | **every number, with its meaning**; `Tuning` names those that come from `constant_team.bin` (`basePosition.o`), so a patch can change them |
| `width.hpp`, `width.cpp` | the sums. No address of PES's in them |
| `pes_adapter.cpp` | where PES asks, and what it reads of its match |

| PES's function | when |
|---|---|
| `0x140688300` | every other logic frame, for each line of the team without the ball |
| `0x1405FBE10` | every logic frame: the widths with the ball, and a first width without it |
| `0x1405FA7C0` | before both: how far each line reaches in the formation the coach drew |

## Without the ball

1. **The number of men in the line sets its width**, not the formation as drawn: `dfLineWidth_3`, `_4`, `_5`. Back line and midfield are treated alike.
2. The coach's settings make it wider or narrower, then neighbours keep a least distance (`minWidth`), and no line is wider than 85 percent of the pitch.
3. The line closes up to `dfLineCloseRate` of that as the ball comes near the back line (`lastLineCloseMaxRate`), and in full with the ball at the own
   box. The farther out the ball, the less.
4. It moves over to the ball's side, so that its near end reaches to 70 percent of the way to the touch line when the ball is wide. A line of three moves
   at most 70 (midfield 90) percent of that, one of two 50 (60), a single man 30. The width stays the same, so the far side opens.
5. The forwards stand 7 m to either side, or `minWidth` a man.

## What each setting changes

A line of four without the ball, from its left to its right end, with the numbers of the patch in the test install (`dfLineWidth_4` 19, `adjustZCompact`
2.85, `minWidth` 6):

| setting | ball in the middle, 10 m into their half | the same, ball 25 m to the left | ball in the middle at the own box |
|---|---|---|---|
| Compactness 5, attack level 2 | -19 .. 19 | -24 .. 15 | -12 .. 12 |
| **Compactness** 1 | -22 .. 22 | -24 .. 20 | -13 .. 13 |
| Compactness 8 | -17 .. 17 | -24 .. 11 | -11 .. 11 |
| Compactness 10 | -16 .. 16 | -24 .. 8 | -10 .. 10 |
| **attack level** 0, all back | -13 .. 13 | -24 .. 3 | -8 .. 8 |
| attack level 1 | -16 .. 16 | -24 .. 9 | -10 .. 10 |
| **Swarm the Box**, while it is on | the same | **-34 .. 5** | the same |

- **Compactness** 1 to 10 takes 5.7 m off either half: 11 m between the full backs. 5 and 6 are about the same; the near man always stays with a wide ball, so
  all of it is taken from the far side.
- **Attack level** 0 takes off 6 m on either side and level 1 half of that. From 2 on it does nothing.
- **Swarm the Box** changes no width: the whole line goes 10 m farther over, up to the touch line (not a back line of three).
- **Teams of a low level** (0 and 1) hardly close up.
- **A fluid formation** (one drawn with the ball, one without) lets the forwards stand as wide as drawn without the ball, up to 40 m to either side.
- No other setting changes the width without the ball.

## With the ball

Here the formation counts as drawn, wider or narrower by Compactness (midfield and forwards). With the ball at the side the near man of the midfield goes to
three quarters of the way to the touch line and the far one comes inside. As the ball comes from 10 m into the other half to the box, midfield and forwards draw
in to the width of the goal area and a little more. What single men make of it is decided later (docs/atlas, `basePosition`, "With the ball: across").

## Proof

`pes_match_check` with a development harness (not in the repository) that puts random situations into a running match's memory: 0 of 552,163 calls of the three
functions differ, and every line here ran. Three stretches, 7,500 frames, are the same with PES's functions and with ours, byte for byte.

Evidence: [pes-re-defensive-shape](../../../docs/re/pes-re-defensive-shape.md), section 7.
