# Fouls

How PES's referee judges a contact between two men (`0x1405B7470`), written by hand in place of the translated function.

| file | holds |
|---|---|
| `foul.hpp`, `foul.cpp` | the rules: points, card, exceptions. No address of PES's in them |
| `pes_adapter.cpp` | where PES asks, and what the rules read of its match |

A contact earns points, always the same for the same contact:

| | up to | for |
|---|---|---|
| angle (`0x1405B6970`) | 40 | coming from behind; much less if the victim stays on his feet |
| speed (`0x1405B7200`) | 30 | closing at 2 to 30 km/h |
| action (`0x1405B6D40`) | 100 | the kind of challenge, the victim's fall, stopping a man past the last defender, missing the ball |

The level (`0x1405B6800`): a foul from 40 points (60 in the box he attacks), a warning from half-way to 80, a yellow card from 80, a red one from 110.
Around the points:

- No foul: a clean challenge that won the ball and did not come from behind; a goalkeeper, or a blocker, whose ball it was to play; the shooter hit
  after his shot.
- Without having played the ball, only running into the man he went for is a foul, and never in the box.
- A warning (level 2) is remembered for 45 minutes: a third of its points is added to the next foul. That can make it yellow, not red.
- Bringing down on purpose a man who no longer had the ball is yellow at least.
- In the box he has to fall, or it was meant. The penalty spares the card; stopping a chance there is yellow, not red.
- A foul already waiting for the whistle is replaced only by one of as many points.

The foul then waits for the whistle ([pending_foul.hpp](../pending_foul.hpp), [referee](../referee/README.md)).

Proof: `pes_match_check` runs PES's function and ours one after the other ([developing](../../../docs/developing.md)). Play has few contacts (4 calls),
so a development harness (not in the repository) put random ones into a running match's memory: 0 of 161,951 differ, 40,012 of them fouls, of every
level and kind, and every line here ran. Evidence: [pes-re-duels-fouls](../../../docs/re/pes-re-duels-fouls.md), section 2.
