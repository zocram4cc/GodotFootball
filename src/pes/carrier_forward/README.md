# The pass forward

Whom the man on the ball passes forward to, and how. PES's own rules, written by hand in place of a translated function and its three parts.

| file | holds |
|---|---|
| `numbers.hpp` | **every number, with its meaning.** The one place to change it |
| `forward.hpp`, `forward.cpp` | the sums. No address of PES's in them |
| `pes_adapter.cpp` | where PES asks, the walk over the mates, and what the rules read of its match |

Considered is a mate 6 to 45 m away, within 30 degrees of where he is going. Then, in this order:

| pass | who gets it | what must be right |
|---|---|---|
| **To the feet** | **the farthest forward.** A Classic No. 10 (where that style works for his position) before all others | the pass is open enough: mark 2 to 4 by the stage of the attack, 4 near his own goal ([carrier_passes](../carrier_passes/README.md)); no opponent within 1.5 m of the mate, 5 m at the back, 8 m if that opponent would be in range for a shot; no three opponents within 7 m (two in his own half); he turns no more than 80 degrees; not straight back to the man he has it from |
| **Into the space ahead** | the last one that is right | 5 to 20 m; not beyond the offside line or the edge of the box; no opponent within 5 m of the place, the mate 2 m nearer to it than any |
| **A high ball** | the farthest forward | hardly ever: PES compares a distance with a squared one there, surely by mistake |

He does not think of it close to the goal, nor while the ball is still coming to him and nobody is near.

A pass to the feet becomes a **one-two** when both can do it ([carrier_one_two](../carrier_one_two/README.md)).

## Proof

`pes_match_check` ([developing](../../../docs/developing.md)) with a development harness (not in the repository) that puts random situations into a
running match's memory: 0 of 42,395 calls differ (2,887 passes to the feet, 1,589 into space, 45 high ones), and every line here ran. Four stretches of
play, 9,000 frames with two goals, are the same with PES's function and with ours, byte for byte.

Evidence: [pes-re-carrier-ai](../../../docs/re/pes-re-carrier-ai.md), section 4.5.

`open_side.hpp`, `open_side_adapter.cpp`: 0x142124CC0 by hand. UNPROVEN: not built, not compared.
