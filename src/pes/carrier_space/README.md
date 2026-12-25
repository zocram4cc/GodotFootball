# The pass into space

Whether the man on the ball plays a mate into the space in front of the goal, and which one. PES's own rules, written by hand in place of four translated
functions.

| file | holds |
|---|---|
| `numbers.hpp` | **every number, with its meaning.** The one place to change it |
| `space.hpp`, `space.cpp` | the sums. No address of PES's in them |
| `pes_adapter.cpp` | where PES asks, the walk over the mates, and what the rules read of its match |

**First: does he go himself?** In range of the goal, 20 m in front of him free and no opponent within 6 m of the ball: then no pass. Nor when his shot is blocked,
nor while the ball still comes to him higher than 1 m.

**A mate can be played to** (`CanBePlayedTo`) when all of this is right:

- not beyond the offside line, the place not beyond the penalty spot, and he is at least as good a receiver as the man on the ball himself
- the place 6 m or more away, the mate no more than 20 m along the pitch and 40 m along and across together
- the pass is wide open and shorter than 20 m, or he turns less than 90 degrees for it (120 with the ball at his feet)
- nobody stands where the ball sets out: 1 to 6 m from it
- no opponent near the mate who is ahead of him, runs the same way or cuts off the way

**Worth it** is only a place within 15 m of the goal or behind the line of the defence, and only a mate who

- has a free way to the goal, or runs at it with more than 14 km/h (10 when the place is near), or
- is within 20 m of the goal, nearer than the man on the ball, who does not have it straight in front of him.

**Of several** the one who sees more of the goal gets it when the man on the ball stands in front of it. Else the team's Attacking Area decides: the widest for
the wings, the most central for the middle. With room and a mark of 2 the ball goes to his feet instead.

## Odd, and kept

A mate right beside him who runs the same way is refused within 2.8 m, surely meant to be 8: PES compares a squared distance.

## Proof

`pes_match_check` ([developing](../../../docs/developing.md)) with a development harness (not in the repository) that puts random situations into a running
match's memory: 0 of 32,472 thoughts, 31,680 choices and 380,160 tests of a mate differ, and every line here ran. Four stretches of play, 9,000 frames with
two goals, are the same with PES's functions and with ours, byte for byte.

Evidence: [pes-re-carrier-helpers](../../../docs/re/pes-re-carrier-helpers.md), sections 1.1 and 1.2.
