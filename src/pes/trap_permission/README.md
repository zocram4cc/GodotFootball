# May he take the ball now?

Before a man, a human's or the computer's, controls the ball with a first touch, PES asks this. A no lets the ball run on. Interceptions, rebounds
and passes that slip through are made here.

| file | holds |
|---|---|
| `numbers.hpp` | the numbers of PES's program, with their meaning. Those of PES's file `trap.o` come in from the installation, so a patch still works |
| `permission.hpp`, `permission.cpp` | the rules. No address of PES's in them |
| `pes_adapter.cpp` | where PES asks, and what the rules read of PES's match |

## The rules, in their order

1. **Only the first few think of it:** the four soonest at the ball of a side, and its two nearest.
2. **The wait** after the last touch: shortest after a mate's pass, longer after an opponent's touch, longest after a shot. A good Ball Winning saves up to a
   tenth of a second on a loose ball. Three times as long after his own pass, twice after his own touch shortly before.
3. **His own side's shot at goal is let through**, from 35 km/h on.
4. **Somebody else is already taking it:** a mate, or an opponent who is nearer, comes from another side or touches it within a fifth of a second. A mate who is ordered
   to pass or shoot it keeps him away as well.
5. **On a loose ball he does not take a mate's pass** from the man it is meant for, and stays out of the way of a mate or opponent who is better placed.
6. **Off an opponent's feet** he may take it only from behind the ball, or when the opponent neither has it safely nor shields it: stands so that the other one is
   not nearer to where the ball will be.
7. **The computer's man leaves it to his goalkeeper** when he comes for it (INF: what PES's flag for this says).

Nothing here is left to chance.

## Proof

A development harness (not in the repository) changes what PES's functions read and compares the whole memory of the match
([how](../../../docs/ports/pes-port-BallAtTheFoot.md)): 239,999 changed states in one stretch, no wrong answer, every line ran. In one of them ours crashed on a pointer
the harness had broken and that PES's function did not reach.
`pes_match_check` ([developing](../../../docs/developing.md)) in two stretches: 1,756 calls of the first question, 0 differ. **The second, at an opponent's feet, is
asked by itself only once in those stretches** (0 differ); its rules run within the first question too. The frames of two stretches, 3,000 each, are the same
with PES's functions and with these, byte for byte.

Not known: a flag of what PES gives him to think with (+0x48), without which he neither leaves the ball to his goalkeeper nor takes a mate's hard pass; what two bits
of the flags of a man's body say (read as "his touch, his kick is done"); and what kinds of orders from a pad the numbers 0x3B and 0x0F are.
