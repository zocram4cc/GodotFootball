# The restarts

PES's judge stops play and writes down what comes next, written by hand in place of translated functions.

| file | holds |
|---|---|
| `restart.hpp`, `restart.cpp` | corner or goal kick, and the ball's place for every restart. No address of PES's in them |
| `pes_adapter.cpp` | where PES asks, and the match's record of the stoppage |

| PES's function | when |
|---|---|
| `0x14050E770` | every stoppage ends here: which restart, whose, why, and where. The kick-off, the shoot-out and the end of a period, still translated, call it too |
| `0x14050EC90` | the whistle for a foul: the record gets the card (1 none, 2 a warning, 3 yellow, 4 red) |
| `0x14050E110` | a goal, with the scorer's and the assist's ball events. An own goal has no assist |
| `0x14050E020` | corner or goal kick, by the end the side that played the ball last attacks |
| `0x14050E320` | a throw-in |
| `0x14050B2D0` | the ball went in, but the scorer was offside |

A free kick in the side's own goal area is taken from the goal kick's place. Who scored and
who assisted: [goal](../goal/README.md).

Proof: `pes_match_check` ([developing](../../../docs/developing.md)) with a development harness (not in the repository) that puts random situations
into a running match's memory: 0 of 73,500 differ, among them 8,909 goals, 22,040 whistles and 18,404 stoppages with every restart. Every line here
ran but the two for one kind of training (PES's number 24). Four stretches of play, 9,000 frames with two goals and a whistled foul, are the same with
PES's judge and with ours, byte for byte. The bytes between the fields of a ball event (+0x2F, +0x61 to +0x63) PES copies from its stack without setting
them; so the goal and the judge's tick call at PES's depth and find what PES's do (31-12-26: with other calls below, one goal in a match at Beginner
differed there, and nobody reads those bytes).
Evidence: [pes-re-duels-fouls](../../../docs/re/pes-re-duels-fouls.md), sections 2.1 and 2.7.
