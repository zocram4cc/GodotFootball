# When the goalkeeper comes out

Whether he leaves his goal for a man who has the ball, or for a ball nobody has. PES's own rules, written by hand in place of a translated function and two
parts of it.

| file | holds |
|---|---|
| `numbers.hpp` | **every number, with its meaning.** The one place to change it |
| `rush.hpp`, `rush.cpp` | the sums. No address of PES's in them |
| `pes_adapter.cpp` | where PES asks, the order of the questions, and what they read of its match |

**No luck and no points.** Asked every frame, so he can turn back. Once on his way he goes on a little more easily.

## An opponent has the ball

- He looks 1.1 s ahead. The ball has to be nearly in front of the goal: 6.4 m to each side of the middle, for an **Offensive Goalkeeper 17 m**.
  If the man turns away from the goal by more than 120 degrees, only from 3 m outside the box's line on.
- He goes if he is there first (within 0.3 s and more than 1 s before the man), or if his way is less than half (0.47) of the man's way to the goal.
- If he is not surely first he has to face the ball: within 10 degrees with GK Awareness 99, 14 with 60.
- He does not run into a pass he can read. With GK Awareness 99 he reads the kicker's last 0.25 s, with 40 nothing.
- When the man shoots he goes only from within 6 m of the ball, if it comes at him and he stands in its way.

## Nobody has it

- Not if he needs more than 3.3 s.
- **A low ball:** the opponent must need 1.2 times as long as he does. A Defensive Goalkeeper wants 1.3, an Offensive one 1.1.
- In the goal area he goes even if he is late, when the opponent needs more than 1.2 s.
- To the side he covers 14.6 m from the middle, a Defensive Goalkeeper 9.2, an Offensive one 20.1.
- **A high ball** inside the box he takes if his hands are on it before the opponent; just inside the box's edge he stays.
- If a team-mate can have it 0.5 s before the opponent, and at most 1.2 s after him, he leaves it to the mate.
- A ball that goes past the goal he leaves, unless everybody else needs 4 s more than he does (2 s right before the goal).

## Odd, and kept

- M. Neuer, by his number (33185), comes out for balls every other goalkeeper leaves; so does who has our skill "Sweeper Keeper"
  ([player_skills](../player_skills/README.md)).
- For a ball that lies still behind the line, PES divides by zero and takes the answer for "goes into the goal".
- Whether a ball at an opponent's feet is far to the side is compared with the goal area's distance from the middle line (47 m), so it never is.

## Asked of other modules

A ball one of our own men has (`1421153C0`) and whether a ball is high (`1405083A0`, both [keeper_asks](../keeper_asks/README.md)), and when his hands reach it
(`140507770`, [head_height_time](../head_height_time/README.md)).

## Proof

`pes_match_check` ([developing](../../../docs/developing.md)) with a development harness (not in the repository) that puts random situations into a running match's
memory: 0 of 110,440 calls differ (he comes out in 10,127 of them), and every line here ran.

A whole match, 39,270 frames, is the same with PES's functions and with ours (defender_press, defender_tackle, keeper_rush and keeper_save together),
byte by byte.

Evidence: [pes-re-goalkeeper](../../../docs/re/pes-re-goalkeeper.md), sections 11 and 12. That report takes the number 33185 for a state of the ball; it is a player's.
