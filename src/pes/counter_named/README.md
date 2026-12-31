# The two men named for a counter run

The [counter run](../counter_run/README.md) asks these first, written by hand: each may name one man, who is then taken whatever the other tests say
and is worth 200.

## The free corner (`0x14060BDD0`)

In the first 3 s after the ball is won (and unless the team's tactic 1 is on), with the ball within 22 m of their back line and at least 20 m back in our half:
if no opponent stands within 12 m along and 16.5 m across of the corner of their line on the ball's side (a centre-back who keeps to the middle does
not count), the nearest second striker, winger or striker to that spot is named. Not a Fox in the Box, not a man the coach has given a task.

## Down the side (`0x14060B590`)

Within 3.2 s of winning the ball, or up to 5 s when it was won deep: our man on the ball faces up the pitch (within 100 degrees) and is not
pressed (`0x1404C8E60` of him, OPEN what it measures), the ball low and at least 14 m in our half, their line not too high. PES takes the side he would reach
5 m on. Unless a named or starting runner already makes for that side, the second striker, winger or striker ahead of the ball by 12 m or more,
free of opponents, is named who is nearest to their line at that touch line and has no better-placed team-mate.

## Proof

- `pes_match_check`, 0 differ: 711-701 seed 5 and 701-702 seed 3 at `--level 5` (first 9000 frames), 1087 and 1086 calls of each search. At levels 0
  and 2 (701-702 seed 3, and the freehand match 702-732 seed 7) the manager's limit for counter runs is 0 (table `0x142645A40`, rows `0x0E` to `0x11`:
  counter runs from Professional on), so the counter run is never weighed and neither search is asked.
- Every line and both ways of every condition ran in a comparison (gcov), with a harness, not kept in the tree, making up the situation and the other
  functions' answers: 217400 and 217200 calls of each, 0 differ.
- Whole matches in every byte of every frame, `pes_match` against one built from OldPes `160d541ed`: 711-701 seed 5 (51398 frames) and 701-702 seed 3
  (45336 frames). Only the frame's computing time and the commit in `MatchDebug` differ.
