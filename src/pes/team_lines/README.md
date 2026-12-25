# The three lines of the team

How high the back line, the midfield and the forwards stand, for the team without the ball and for the team with it. Every man's place starts from
here. PES's own rules, written by hand in place of the translated line builder `0x1405FBCB0` and its eleven parts.

| file | holds |
|---|---|
| `numbers.hpp` | **every number, with its meaning**; `Tuning` names those that come from `constant_team.bin` (`basePosition.o`), so a patch can change them |
| `lines.hpp` | what goes in and what comes out |
| `without_the_ball.cpp`, `with_the_ball.cpp` | the sums for the two cases |
| `corrections.cpp` | the back line drops with a covering man, and steps up behind a midfield that is still far up |
| `pes_adapter.cpp` | where PES asks, and what it reads of PES's match. All addresses are here |

Places are metres from the halfway line, seen from the team: -35 is its own box, +35 the opponents'. They are **wishes**: how fast the men get there is
decided by their running, not here. Both cases are reckoned all the time, by turns, so at the loss of the ball the other lines are ready at once.

## Without the ball

1. The back line follows the ball. It is deepest, 1 m inside the own box, up to one place of the ball, and highest, 5 m inside the own half, from
   another; in between it goes evenly. **All settings of the line move these two places of the ball, not the line itself**, so they do nothing while
   the ball is very deep or very far up.
2. It never stands nearer to the ball than `marginTargetLineX` (10 m), unless an opponent on the ball turns away from the goal: from 65 degrees on the
   distance shrinks, and it is gone when he faces the other way. At its own box the line comes up to 4 m behind a ball that is played away.
3. The forwards stand one length of the block ahead of the back line, the midfield some percent of the way between. It leaves at least
   `minDistMF_DF` to the back line.
4. A man who covers behind his line takes the line down with him, the back line by 6 m at most. If fewer than two of the midfielders are back, the back
   line steps up by up to a quarter of the gap.

## With the ball

The forwards go up with the ball, from about the halfway line to 7 m inside the opponents' box, and the back line follows at the length of the block,
but never past the own box or more than 2 m over the halfway line. For five seconds after a kick-off they wait 20 m of the ball's way longer, until eight
seconds it fades. The midfield keeps the place the coach drew between the two and moves up to the forwards as the ball comes near the opponents' box.

## What each setting changes

Back line / front of the midfield / forwards, by the ball's place, with the numbers of the patch in the test install (`dfLineCenterAdjustMax` -8,
`...Min` -20, `lengthDf` 46, `lengthOf` 40), an opponent on the ball facing the goal, before the corrections of 4.

| setting | ball at -15 | ball at the halfway line | ball at +15 |
|---|---|---|---|
| Frontline Pressure, Defensive Line 5, Compactness 5, attack level 2 | -25.0 / 9.6 / 19.7 | -15.6 / 21.2 / 29.1 | -10.0 / 19.8 / 34.7 |
| **Defensive Line** 1 | -26.5 / 8.1 / 18.2 | -18.1 / 18.7 / 26.6 | the same |
| Defensive Line 10 | the same: 10 m to the ball | -12.5 / 24.3 / 32.2 | the same |
| **Compactness** 1 | -25.0 / 10.7 / 21.0 | -15.6 / 22.4 / 30.4 | -10.0 / 20.6 / 36.0 |
| Compactness 10 | -25.0 / 8.3 / 18.0 | -15.6 / 19.8 / 27.4 | -10.0 / 18.7 / 33.0 |
| **All-out Defence**, Defensive Line 5 | -27.5 / 3.8 / 13.2 | -19.1 / 14.2 / 21.6 | -10.8 / 15.5 / 29.9 |
| All-out Defence, Defensive Line 1 | -28.1 / 3.2 / 12.5 | -19.8 / 13.6 / 20.9 | -11.4 / 14.0 / 29.3 |
| All-out Defence, Defensive Line 10 | -25.4 / 6.0 / 15.3 | -17.0 / 16.4 / 23.7 | -10.0 / 17.2 / 30.7 |
| **attack level** 0, all back | -25.0 / -1.9 / 5.7 | -14.4 / 10.2 / 16.3 | -8.8 / 12.8 / 21.9 |
| attack level 1 | -25.0 / 3.8 / 12.7 | -14.4 / 16.3 / 23.3 | -8.8 / 17.8 / 28.9 |
| attack level 3 | -25.0 / 13.4 / 19.7 | **-10.1 / 36.2 / 34.6** | -5.0 / 41.2 / 39.7 |
| attack level 4, all forward | -25.0 / 20.9 / 19.7 | -10.1 / 45.5 / 34.6 | -5.0 / 50.6 / 39.7 |
| **Gegenpress**, while it is on | -25.0 / 17.2 / 19.7 | -14.7 / 29.7 / 30.0 | -10.0 / 26.0 / 34.7 |
| **Swarm the Box**, while it is on | -25.0 / -3.1 / 19.7 | -15.6 / 16.0 / 29.1 | -10.0 / 14.5 / 34.7 |

- **Defensive Line** from 1 to 10 is worth 5.6 m of height with Frontline Pressure and 2.8 m with All-out Defence, and only with the ball in the middle
  of the pitch. With Frontline Pressure each step counts the same; with All-out Defence the last steps count most.
- **Defensive Style** is worth more than the slider: All-out Defence stands 3.5 m deeper, is 4 m shorter (`lengthDf_Retreat`) and keeps the midfield at
  40 percent of the way instead of `closeRate_DF_FW` (52).
- **Compactness** shortens the block by `adjustXCompactFW` (0.33 m) a step, 3 m from end to end. What it does to the width: [line_width](../line_width/README.md).
- **Attack level** 2 is an exception in PES's rules: only there the line is 5 m deeper (3.75 m at 0 and 1), so the step from 2 to 3 lifts the whole
  back line by about 5 m, and the midfield is then no longer held at 40 percent. Level 4 moves only the midfield further. With the ball a level is
  worth 1.8 m of height when the ball is deep, nothing when it is at the opponents' box.
- **Gegenpress** also lifts the deepest place of the line by 5 m. **Swarm the Box** holds the midfield at 40 percent and lets it drop to 2 m from the
  back line.
- **A fluid formation** (one drawn with the ball, one without) puts the midfield up to 10 percent of the way farther up, the deeper the coach drew it: from
  5 m between its foremost and rearmost man on, all of it at 12 m.
- **Teams of a low level** play a longer block: 10, 7.5, 5 and 2.5 m more at levels 0 to 3.
- Support Range, Build Up, Attacking Area, Positioning, Containment Area and Pressuring do nothing here.

## Restarts

| restart | without the ball | with the ball |
|---|---|---|
| kick-off | as above | back line at `kickoffDfLineX` |
| throw-in | back line 2 m ahead of its rearmost man, but at least 10 m behind the spot | the forwards stay before the opponents' back line |
| goal kick | up to 5 m deeper at the two lowest levels; forwards not beyond the opponents' line | forwards at 12 m at most, block at most 33 m long |
| corner | midfield at the penalty spot | back line 10 m behind the opponents' rearmost man, INF |
| free kick | at the box, but 10 m from the ball; it falls to the goal area 0.8 s before the kick | as above |

## Proof

`pes_match_check` with a development harness (not in the repository) that puts random situations into a running match's memory: 0 of 182,368 calls
differ (4,448 of the match itself, the rest random), and every line here ran. Three stretches, 7,500 frames, are the same with PES's function and with
ours, byte for byte.

Kept as PES has it, though surely not meant: the speed at which a ball counts as played away is a 54th of the 30 km/h written there; at a throw-in
and with a sprung offside trap a place in the team's own frame is taken for one along the pitch. Both are marked in the code.

Evidence: [pes-re-defensive-shape](../../../docs/re/pes-re-defensive-shape.md), sections 6, 14 and 15.16.
