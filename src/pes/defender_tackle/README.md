# Whether a defender tackles

Whether he may make a standing tackle now, and whether he may slide. PES's own rules, written by hand in place of two translated functions and three parts of them.

| file | holds |
|---|---|
| `numbers.hpp` | **every number, with its meaning.** The one place to change it |
| `tackle.hpp`, `tackle.cpp` | boldness, timing, reach. No address of PES's in them |
| `pes_adapter.cpp` | where PES asks, the order of the questions, and what they read of its match |

**No luck and no points.** PES asks a row of questions every frame; the first no ends it. The tackle is asked before the slide, the slide only every other frame.

**Boldness.** The playing style Destroyer and the most aggressive defending make a man bolder. A booked man has none at all.

| | tackle (0 to 2) | slide (0 to 3) |
|---|---|---|
| Destroyer | 1 | 1 |
| most aggressive defending | 1 | 2 |
| Pressuring "Aggressive"; Tight Marking on his man; late and behind; below 30 percent stamina | - | 1 each |

**The tackle** needs all of these:

- He sees the ball (within 135 degrees) and the carrier (112.5), and the ball is within 2 m of the carrier.
- From behind (more than 135 degrees off the carrier's front) he goes only if he does not come straight at his back: 45 degrees, bold 11.25, boldest any way.
- He presses, or somebody covers him within 10 m, or the carrier's touch has just begun. How far in the touch he still dares stands in PES's `tackle.json`
  (`check_SaftyRate_No_Cover`, `check_SaftyRate_Last_Line`; 1 and more: never).
- Before a pass or shot his foot must be there in time, at most 0.075 s late, bold 0.1, boldest 0.125.
- No team-mate is at it, nobody stands in the way, and he cannot simply take the ball: 1.75 m nearer to it than the carrier, 2.75 m if they run at each other.
- PES's motions have a tackle that reaches the ball.

**The slide** needs all of these:

- He is one of the two of his team who are nearest to the ball, and the team level is 3 or more.
- The place where he meets the ball is within 4 m, 0.8 m more for each boldness, and the ball no higher than 0.5 m.
- He runs at it: 22 km/h, the boldest 11.
- In his own box only with boldness 3.
- No team-mate slides, no opponent is in his path (1.5 m to each side, the boldest 0.9).

## Odd, and kept

- Whether a team-mate already tackles is timed by the carrier's motion, not by the team-mate's: surely a slip.
- `aggression` as an ability plays no part here.
- After one kind of event of his own (11; not known what it is) a man does not slide for 10 s.

## Asked of other modules

Whether the slide reaches a loose ball (`140973000`, [slide_loose_ball](../slide_loose_ball/README.md)) or one an opponent has (`140972870`, [defender_search](../defender_search/README.md)). Which
motion the tackle becomes is not here.

## Proof

`pes_match_check` ([developing](../../../docs/developing.md)) with a development harness (not in the repository) that puts random situations into a running match's
memory: 0 of 26,657 calls differ for the tackle and 0 of 1,825,052 for the slide (106 and 1,826 times yes), and every line here ran.

A whole match, 39,270 frames, is the same with PES's functions and with ours (defender_press, defender_tackle, keeper_rush and keeper_save together),
byte by byte.

Evidence: [pes-re-defender-decisions](../../../docs/re/pes-re-defender-decisions.md), sections 2 and 3. That report calls the slide's 11 to 22 an angle; it is a speed.
