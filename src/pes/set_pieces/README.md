# Set pieces: who takes them, and the wall

PES's own rules, written by hand.

| file | holds |
|---|---|
| `numbers.hpp` | **every number, with its meaning** |
| `takers.hpp`, `takers.cpp` | who takes a kick-off, a throw-in, a goal kick, a corner, a free kick, a penalty |
| `wall.hpp`, `wall.cpp` | how many men stand in the wall, and which |
| `pes_adapter.cpp` | where PES asks, what is read of its match, and where the wall stands |

## Who takes it

| set piece | taker |
|---|---|
| kick-off | the man whose place in the line-up is nearest to the other goal. Whoever plays in the middle counts as 12 m nearer, wingers and side midfielders as 15 m farther away. A second man only if a player asked for it |
| throw-in | the nearest full back or midfielder; full backs and side midfielders only on their own side. A full back throws unless somebody else is 20 m nearer; defensive and attacking midfielders count as 10 m farther away |
| goal kick | the goalkeeper |
| corner | the game plan's man for that corner, else the best at it (never the goalkeeper or the striker) |
| penalty | the game plan's man, else the best at it |
| free kick | see below |

A free kick goes through these questions, and the first answer counts:

1. The game plan's man: for short ones below 32 m from the other goal, for long ones below 60 m.
2. Whoever stands at the ball already.
3. The goalkeeper, straight in front of the own goal: less than 28 m away, or behind the front line of the penalty area.
4. In the own half, the centre back or full back whose place is nearest (but not the man who stays up front).
5. More than 60 m from the other goal, the nearest man of all but the forwards.
6. The best at it.

Only the man at a corner, a penalty or a free kick is chosen for how well he kicks; everybody else only for where he plays.

## The wall

It stands 9.15 m from the ball. One man covers the middle of the goal, more of them the near post and 1.3 m beside it.

| from | men |
|---|---|
| in front of the goal, near the penalty area | 6 |
| up to 25 m | 6 straight in front, down to 4 from the side |
| up to 29 m | 5 to 3 |
| up to 32 m | 4 to 2 |
| up to 36 m | 2 to 1 |
| up to 40 m | 1 |
| beside the penalty area | 2, or 3 near its front corner |
| at the goal line | 1 |

The men come from the front of the line-up: first number 11 of it, then 10, and so on; a man who is needed elsewhere is left out as long as there are enough.
If the ball lies in the middle and a taker has the foot that bends it around the wall, the tallest stand first.

`INF` marks what is inferred, not proven: mainly the names of a few fields. Where the other players stand is not here; PES's own functions still place them.

## Proof

0 of 40,700 random situations and of the real calls beside them differ, among them trainings, shoot-outs and sides with hardly a man left, and every line here
ran. A whole match with extra time and a shoot-out (25,027 frames) and a stretch with a goal (2,839) are the same byte for byte with PES's functions and with these.

Evidence: [pes-re-setpiece-choreography](../../../docs/re/pes-re-setpiece-choreography.md) 5, [pes-re-setpiece-kicker](../../../docs/re/pes-re-setpiece-kicker.md).
