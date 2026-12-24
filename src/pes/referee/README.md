# The referee

PES's own rules for what the referee decides, written by hand in place of translated functions. So far: whether to play advantage.

| file | holds |
|---|---|
| `advantage.hpp`, `advantage.cpp` | the rules. No address of PES's in them |
| `pes_adapter.cpp` | where PES asks, what the rules read of its match, and the late card they may drop |

**Advantage** (`0x14050FF50`, asked every tick while a foul is pending). The whistle is held for 0.8 seconds. In the last third of that time the
referee waves play on if

1. the foul allows it: no offside, no dive, no foul on a goalkeeper who holds the ball; penalties, red cards and what else the severity
   decides are still translated code (`0x1405103E0`);
2. the fouled side has a man who can go for the ball, and was the last to play it;
3. he gets there no later than the other side's man. Once the ball has travelled three metres since it was last played, both are measured to
   where it is expected, and its way so far counts against the side that fouled.

The whole tick of the judge (`0x14050B490`) is here: an advantage lasts 4 seconds, twice as fast while the fouled side has the ball, a second less for
each pass; it is called back when the other side has the ball or wins the race to it; the whistle waits for a shot; a goal beats the foul.

State: **not proven**. Play: 911 calls, none of ours wrong; PES also writes `0x15B42757C` (4 bytes) and a byte on its heap, not declared yet. Random
situations: 94 of 34,500 differ, in the match record at +0x110 and +0x144 only, both written by PES's routines for the ball out of play
(`0x14050E110`, `0x14050E020`, `0x14050E320`). Not known why: declaring the two places above did not change it. To look at next: whether those
routines write bytes of the stack they never set.
Evidence: [pes-re-duels-fouls](../../../docs/re/pes-re-duels-fouls.md), section 3.
