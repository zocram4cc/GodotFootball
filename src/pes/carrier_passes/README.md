# What the man on the ball sees of his passes

For every mate: can he get the ball at all, and how open is a pass to his feet and one into the space ahead of him. All passes, the cross and the
clearance are decided on these marks. PES's own rules, written by hand in place of a translated function and its two parts.

| file | holds |
|---|---|
| `numbers.hpp` | **every number, with its meaning.** The one place to change what counts as open |
| `passes.hpp`, `passes.cpp` | the sums. No address of PES's in them |
| `pes_adapter.cpp` | where PES asks, and what the sums read of its match |

## Who can get it

Not a mate who is offside 0.3 s from now, leaves the pitch, lies, dives, staggers or falls, handles the ball or is injured. The offside line is the
farthest of the five opponents nearest to their goal, without the goalkeeper, or the ball. It is not looked at after a throw-in, goal kick or corner.

## How open a pass is

**The opponent who leaves it the least room decides.** He is taken from where he will be when the ball leaves.

| he is | the pass has |
|---|---|
| in a band of 5 m along the way, or within 1 m of its line (1.5 m if he slides) | no room |
| elsewhere | (his distance from the line - 1 m) against what he reaches: 0.3 times the square of the ball's way to him, at most 0.6 times it |

The room in percent gives the mark, 0 to 5: from 10, 40, 60, 100, 130 on. So a man far along the pass guards more of it than one near the ball.
Opponents behind the man on the ball do not count, those behind the receiver only from the side.

**A hard pass makes every opponent reach farther:** played first time (a fast ball, a long way, back where it came from; One-touch Pass halves it), turned
away from it, a bouncing ball, running among four opponents. A low pass of 99 takes 30 percent off, 80 nothing.

The space goes 8 to 13 m ahead of the mate (the faster he runs), up to 45 degrees away from the man on the ball; beyond the edge of the box less.

## Proof

`pes_match_check` ([developing](../../../docs/developing.md)) with a development harness (not in the repository) that puts random situations into a
running match's memory: 0 of 32,808 calls differ, each with up to 20 passes, and every line here ran. Four stretches of play, 9,000 frames with two goals,
are the same with PES's function and with ours, byte for byte.

Evidence: [pes-re-carrier-ai](../../../docs/re/pes-re-carrier-ai.md), section 4.
