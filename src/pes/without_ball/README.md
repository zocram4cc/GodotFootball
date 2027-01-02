# A man without the ball, the other side having it

What he does is not his own decision: **his side tells him.** PES's own rule, written by hand in place of a translated function.

| file | holds |
|---|---|
| `without_ball.hpp` | the rules. No address of PES's in it |
| `pes_adapter.cpp` | where PES asks (0x1421128D0), and what the rules read of its match |

| man | does |
|---|---|
| of the field, with an order | the order (press, delay, mark, cover, run to the line...) |
| of the field, no order, his side gave him a man | marks him |
| of the field, no order, no man | goes to his place in the formation |
| goalkeeper | his base position; for a free kick (while it is taken and 4 frames after) where the wall needs him |
| goalkeeper in a replayed match | where the recording says |

PES asks a function there whether marking is worth it; it always answers 5 (`0x141B92460`), so a man with a man to mark always marks.

The orders are given by the side's own AI, for example [who presses](../defender_press/README.md) and [where the lines stand](../team_lines/README.md).

## The other parts of this brain

The man at the ball (`0x142110D30`, [carrier_think](../carrier_think/README.md)) and his side having it (`0x142111DB0`, [side_has_ball](../side_has_ball/README.md));
[ai_brain](../ai_brain/README.md) asks the three (`0x1421019D0`).

## Proof

`pes_match_check` ([developing](../../../docs/developing.md)) in two matches (30,000 frames each), with made-up situations every third call: 0 of
259,354 calls differ, and every line here ran. Not yet done: a whole match with this function against PES's, byte for byte.
