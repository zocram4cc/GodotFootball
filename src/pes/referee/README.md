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

How long an advantage lasts and when it is called back (`0x14050B490`, `0x1405105C0`) is still translated code.

Proof: `pes_match_check` runs PES's function and ours one after the other and compares the answer and what they leave
([developing](../../../docs/developing.md)). A real foul that was whistled: 43 calls, 0 differ, but none got as far as who is nearer the ball. So a
development harness (not in the repository) put random situations into the running match's memory at each of those calls: 0 of 17,200 differ, 3,034
of them waved on, and every line here ran. Evidence: [pes-re-duels-fouls](../../../docs/re/pes-re-duels-fouls.md), section 3.
