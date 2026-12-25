# Support for the man on the ball

How far from him the one mate stands who is told to help, and what makes a place worth going to for the others. PES's own rules, written by hand in place of
the translated functions.

| file | holds |
|---|---|
| `numbers.hpp` | **every number, with its meaning**. They are in PES's program; `support.o` of `constant_team.bin` only says how fast a man gets there |
| `support.hpp`, `support.cpp` | the sums. No address of PES's in them |
| `pes_adapter.cpp` | where PES asks, and what it reads of its match |

| PES's function | when |
|---|---|
| `0x1405E0C60` | for the helper and for men who are asked to support: the distance from the man on the ball |
| `0x1405E05C0` | for every place a man considers: what it costs. PES sends him to the cheapest near his own place; that search is still translated |

## The distance

5 m, and more:

- up to **3 m by Support Range**, evenly from 1 to 10;
- up to 7 m the nearer the ball is to the own back line, nothing near the opponents' line;
- up to **4 m with Build Up on Long Pass**, in the own half and only ahead of the ball (within 45 degrees of the way of the attack, none from 90);
- up to 1 m for a man who is not straight behind the ball, before their box;
- 3 m with the ball at a corner of their box.

With the ball above 1 m he comes to 5 m. At least 6 m otherwise. The one man who is asked to come close stands 10 m nearer, but no nearer than 4 m. While the ball is out of play it
is 8 m.

Metres for a man ahead of the ball, on the ground:

| Support Range | ball deep in the own half | halfway line | near their box |
|---|---|---|---|
| 1, Short Pass | 13.0 | 10.3 | 6.0 |
| 5 | 14.3 | 11.7 | 6.5 |
| 10 | 16.0 | 13.3 | 8.2 |
| 1, Long Pass | 17.0 | 13.0 | 6.0 |
| 10, Long Pass | 20.0 | 16.0 | 8.2 |

## What a place costs

PES keeps a map of the pitch, 70 by 45 places, with how near everybody is to each. A place gets dearer by

1. mates near it, five times as much with Long Pass;
2. nearness to the man on the ball. **Support Range scales this: from 0.5 to 2 with Short Pass, from 2 to 5 with Long Pass.** It counts double for all but the helper, and more the
   deeper the man who looks for a place stands;
3. a mate who stands between it and the ball;
4. opponents near it and opponents who could cut out the pass, a fifth less at the opponents' line. For a centre back within 30 m before the man on the ball both count about ten times.

With **Tiki-Taka** a place without a mate within 8 m (5 m for the man on the ball) costs up to 70 percent less, the farther up the pitch.

So a high Support Range does two things: the helper stands up to 3 m farther off, and everybody else is pushed away from the man on the ball, most with Long Pass.
Defensive settings, Compactness, attack level, Positioning and Attacking Area do nothing here.

Three numbers PES keeps with each player change all this for the man on the ball (`Wishes`); what sets them is unknown, and they are named so.

## Proof

`pes_match_check` with a development harness (not in the repository) that puts random situations into a running match's memory: 0 of 319,812 calls differ, answers included (a number changed by 0.0001 is reported), and
every line here ran. Three stretches, 7,500 frames, are the same with PES's functions and with ours, byte for byte.

Evidence: [pes-re-off-ball](../../../docs/re/pes-re-off-ball.md), section 4.
