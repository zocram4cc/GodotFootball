# How much the opponents hamper a kick

One number from 0 to 1 for a man who is about to kick: the worst of what his three nearest opponents do to him. `kick_error` makes his kicks stray by it.

PES weighs four things of each opponent, and their products: how far away he is, how far to the side of the ball's way he stands, whether the two face
the same way, and what he is doing (a goalkeeper counts double; one who kicks at the ball himself counts more, the more so if both have just begun).
The better the kicker is at this kick, the less that last part weighs. The eleven weights have so many digits that they were surely fitted to examples and
not set by hand; none of them means anything alone.

`numbers.hpp` holds the values, `pressure.cpp` the sum, `pes_adapter.cpp` reads PES's memory. What the actions 11, 13, 14 and 21 are is not known.

## Proof

It replaces `0x140723320`. Compared with PES's by `pes_match_check` on the calls of two stretches of a match and on random opponents (places, facing,
actions): equal to the last bit, every line run.
