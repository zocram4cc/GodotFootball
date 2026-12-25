# The dice

Every man on the pitch has his own: what is left to chance in what he does with his body and the ball (the error of a first touch, of a kick, which of two
motions he takes) is drawn from it, in the order he does it. The same seed and the same orders give the same match.

| file | holds |
|---|---|
| `dice.hpp` | the generator and the ways to throw it. The mean of several shares stays nearer to the middle: that is how PES makes small errors likely and large ones rare |
| `pes_memory.hpp` | where PES keeps a man's seed |
| `pes_adapter.cpp` | the three functions of PES's that throw it: 0 to n, up or down from 0, a chance in percent |

Not in here: the chances PES draws from the clock of the match, which are the same for everybody at one moment.

## Proof

`pes_match_check` over two stretches of a match, and 362,400 calls with changed seeds and arguments, each with the whole memory of the match compared:
0 differ. 5,000 frames of two stretches are the same with PES's functions and with these, byte for byte.
