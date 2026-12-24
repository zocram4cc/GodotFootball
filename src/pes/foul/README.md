# Fouls

How hard PES's referee judges a contact, written by hand in place of translated functions.

| file | holds |
|---|---|
| `foul.hpp`, `foul.cpp` | the points and the card. No address of PES's in them |
| `pes_adapter.cpp` | where PES asks, and what the rules read of its match |

A contact earns points, always the same for the same contact:

| | up to | for |
|---|---|---|
| angle (`0x1405B6970`) | 40 | coming from behind; much less if the victim stays on his feet |
| speed (`0x1405B7200`) | 30 | closing at 2 to 30 km/h |
| action (`0x1405B6D40`) | 100 | the kind of challenge, the victim's fall, stopping a man past the last defender, missing the ball |

The level (`0x1405B6800`): a foul from 40 points (60 in the box he attacks), a warning from half-way to 80, a yellow card from 80, a red one from 110.
What comes before and after is still translated code (`0x1405B7470`): whether the ball was won, an earlier warning, penalties, and the foul's record.

Proof: `pes_match_check` runs PES's functions and ours one after the other ([developing](../../../docs/developing.md)). Play has few contacts, so a
development harness (not in the repository) put random ones into a running match's memory: 0 of 4,001 calls of each function differ, every level came
up and every line here ran. Evidence: [pes-re-duels-fouls](../../../docs/re/pes-re-duels-fouls.md), section 2.
