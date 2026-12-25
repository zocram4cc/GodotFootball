# Which team has the ball

PES asks once a tick for each team. What a team does with or without the ball (its shape, its runs, whether it presses) follows from the answer.

| file | holds |
|---|---|
| `numbers.hpp` | every number, with its meaning |
| `owner.hpp`, `owner.cpp` | the rules. No address of PES's in them |
| `pes_adapter.cpp` | where PES asks, and what the rules read of PES's match |

## The rules, in their order

1. The ball is dead: the side that restarts has it.
2. Somebody is on the ball: his side has it.
3. For a sixth of a second after a pass: the side that passed.
4. After that the ball is loose, and PES looks only every fifth tick; in between and after a shot nothing changes. **It belongs to the side of the man it goes
   to, unless the race for it is still open.** Then the side that had it keeps it.

The race is open while he is not clearly sooner there than the first of the others: a second in his own part of the pitch or for a high ball, half a second
in the middle, a goalkeeper two seconds more, half of it all while he already plays the ball. It is also open while a pass runs past him or has not reached him, and
while one of the others stands within 8 m of him under their own high pass. Farther up than 22 m beyond the middle no race is open.

Nothing here is left to chance, and no ability of a player counts.

## Proof

`pes_match_check` ([developing](../../../docs/developing.md)) in two stretches, and a development harness (not in the repository) that changes what PES's
functions read and compares the whole memory of the match: 356,494 changed states, 0 differ, every line ran. 9,000 frames of two stretches are the
same with PES's functions and with these, byte for byte.

Not known: a flag of a man (+0x1470 of his info) that lets the other side keep the ball, and what marks the events that count at the start of play.
