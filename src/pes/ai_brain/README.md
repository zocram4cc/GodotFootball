# Which part of his brain speaks

A man's brain has three parts: the man at the ball, his side having it, the other side having it. PES's own rule for which of them answers, written by
hand in place of two translated functions.

| file | holds |
|---|---|
| `brain.hpp` | the rules. No address of PES's in them |
| `pes_adapter.cpp` | where PES asks (0x1421019D0, 0x142101930), and what the rules read of its match |

1. One part without the ball thinks, by whether his side has it (a goalkeeper: by who played it last).
2. Then the man at the ball (0x142110D30). **When he has a command, it counts**; else the part without the ball.

The part for his side having the ball (0x142111DB0, also the goalkeeper's throw and kick) is [side_has_ball](../side_has_ball/README.md); the other is
[without_ball](../without_ball/README.md).

## Proof

`pes_match_check` ([developing](../../../docs/developing.md)) in two matches (30,000 frames each), with made-up situations every third call: 0 of
384,040 calls of each function differ, and every line here ran. Not yet done: a whole match with these functions against PES's, byte for byte.
