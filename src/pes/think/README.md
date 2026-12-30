# A man's think: from "it is your turn" to the command

PES's own rules, written by hand in place of three translated functions. Start reading at `think.hpp`.

| file | holds |
|---|---|
| `think.hpp` | the top: does he think this frame ([think_cadence](../think_cadence/README.md)), then act or go on; what a goalkeeper is told to do with his body |
| `act.hpp` | the scripted cases, the action, the reaction delay, the last changes, the command |
| `choose.hpp` | which action: a human's button, a restart, his brain; the goalkeeper's brain over it; what he is doing is finished first |
| `*_adapter.hpp`, `pes_adapter.cpp` | where PES asks (0x140929A00, 0x14092A340, 0x14092C9F0), and what the rules read of its match |

## The order of things

1. **A scripted moment?** A drill, a shoot-out, a dead ball with its own order: that is done, no thinking.
2. **Which action?** A human's button; else his brain ([ai_brain](../ai_brain/README.md): the man at the ball, or his side's order). A goalkeeper's own brain
   wins, unless it only says to get a pass, to press or to stand where he should.
3. **Overruled?** A run ordered while he is still kicking is taken once the kick is 60% of the way to the ball. A save, a jump, a throw or a punt under way
   is finished first. Restarts and the goalkeeper have their own corrections.
4. **Reaction delay.** While it runs he does nothing new (WAIT_TIMER), except a pass-and-go run and what cannot wait; a man with a pad may kick.
5. **Last changes.** Standing on the ball, turned away: a feint. A tackle that must not be made: nothing. Facing the carrier or pressing: possibly delaying.
6. **The command**, made by the action's own object (0x1409F5240).

## Still translated

The goalkeeper's brain (0x142104C90), what MATCH_UP becomes (0x1406295A0), the corrections for restarts and keepers (0x1409F5360, 0x1409F5260), the
action objects that make the command, and what several flags mean (marked in the files).

## Proof

PROOF PENDING
