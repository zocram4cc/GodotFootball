# The places within the lines

Where each man of the team without the ball belongs: how deep in his line, and where across the pitch. The lines come from
[team_lines](../team_lines/README.md) and [line_width](../line_width/README.md). PES's own rules, written by hand in place of `0x140682770` and its parts.

| file | holds |
|---|---|
| `numbers.hpp` | **every number, with its meaning**; `Tuning` names those that come from `constant_team.bin` (`basePosition.o`), so a patch can change them |
| `heights.cpp` | the lines come up and go back with the men, and the two orders that move the back line |
| `places.hpp`, `places.cpp` | the men. No address of PES's in them |
| `pes_adapter.cpp` | where PES asks, and what it reads of its match |

What comes out is a first wish. PES then lets neighbours swap, fills gaps, keeps neighbours together, and gives some men special orders; that code is still
translated.

## The lines wait for the men

The back line is asked for no more than 4 m behind where its men are on average, so it drops with them, step by step, instead of running away from them. Only
the ball can ask for more: the line always stands at least 6 m behind it (where a pass on its way will be, not where it is now). All three lines move by the
same metres, so the block keeps its length. While one of the concepts "line down" and "retreat block" runs, this rule is off and the line goes back at once.

## How deep in the line

| line | place |
|---|---|
| back line | all at its rear edge: a flat line. With an attack level of 3 or 4 a full back goes up to 10 m farther, as the ball gets from 25 to 35 m ahead of the offside line |
| midfield | the outer men in the middle of the band. The inner ones drop with the ball out wide (from 10 to 22 m off the middle): the one next to the ball by half the way to the rear edge, the farthest most |
| forwards | by the attack level: at the rear edge at 0, in the middle at 2, at the front edge at 4. Of three or more, the outer ones stay back: 65 percent of that way, the one near the ball 20 percent. One leads the line and is never deeper than the centre circle, unless the level is 0 |

**Who leads the line:** the man with Counter Target, or a lone forward. Otherwise PES weighs who was drawn foremost, with a bonus for a centre forward, but never
keeps the best it has found, so **the last forward in the squad order leads**. That is kept.

## Across the pitch

- With `dfForceAverageZ` on (test install) the men of a line stand at equal distances between its ends. Off, they keep the distances the coach drew.
- With `dfAdjustZ` on, an inner man of the back line or the midfield moves over to the ball if he is more than 4 m beside it (`dfAdjustZCheckWidthMin`): by up to
  33 percent (`dfAdjustZRateMax`) of the rest, most at some 15 m, only with the ball away from the middle, and less the farther it is along the pitch
  (full to 9 m, none from 28 m).
- A lone man of a line stands at 40 percent of the line's width, on the ball's side.

## What each setting changes

- **Attack level:** the forwards' depth (a quarter of the band a level), and the full backs' push at 3 and 4.
- **Frontline Pressure**, while its concept "line up" runs: the back line comes up 7 m, at most to 5 m inside the own half and 5 m past the ball.
- **Deep Defensive Line:** the back line drops up to 5 m as the ball comes to our box and the man on it looks at our goal (within 60 degrees; nothing from 120).
  Never into the box; a line in the box drops half of it. Away from the box this instruction does nothing here.
- **Counter Target:** a forward stands at the front edge and leads the line; a defender or an inner midfielder stands 10 m farther up.
- **A fluid formation** (with `defenceFormationTest2` on): midfielders and forwards take depth and distance from the middle as drawn for play without the ball,
  fitted between the lines. A line drawn flatter than 2.5 m stands flat.
- Defensive Line, Compactness, the styles and the other instructions act through the lines only. Support Range, Build Up, Attacking Area, Positioning and
  Pressuring do nothing here.

## Proof

`pes_match_check` with a development harness (not in the repository) that puts random situations, formations and tuning into a running match's memory: 0 of
33,773 calls differ, and every line here ran. Three stretches, 7,500 frames, are the same with PES's function and with ours, byte for byte.
In a whole match on 26-12-26 six calls before the first kick differ in the sign of a zero: where the defenders are (`+0x7D58`) is 0 in PES and -0 here. Nothing depends on it:
whole matches are the same byte for byte.
