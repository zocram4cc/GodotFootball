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

Proof: `pes_match_check` runs PES's function and ours one after the other ([developing](../../../docs/developing.md)): 0 of 3,024 calls differ in play,
with an advantage waved on. A development harness (not in the repository) put random situations into a running match's memory: 0 of 114,000 differ,
and every line here ran but the shoot-out's. Three stretches of play (1,300 frames with that advantage, two of 2,500) are the same with PES's judge and
with ours, byte for byte; the two longer ones were run before the last correction (offside and the ball over the goal line).

When the ball is out, PES copies two ball events of 0x64 bytes from its stack into the match's record, bytes it never set included (event +0x2F, +0x62).
They differ from run to run of the check unless both sides find the same bytes there.
Evidence: [pes-re-duels-fouls](../../../docs/re/pes-re-duels-fouls.md), section 3.
