# Where the first touch goes

How far ahead of him a man lays the ball with his first touch, when it is there, and how long the touch binds him.

| file | holds |
|---|---|
| `numbers.hpp` | the numbers of PES's program, with their meaning. Those of PES's file `trap.o` come in from the installation, so a patch still works |
| `target.hpp`, `target.cpp` | the rules. No address of PES's in them |
| `pes_adapter.cpp` | where PES asks, and what the rules read of PES's match |

## The rules

- **How far:** by how he moves before the touch and how he wants to move after it (stand, run, dash: nine lengths). An ordered dash or burst stretches the length
  to a least one. A man who already has a pass or shot in mind lays it up at a length of its own.
- **110 of PES's motions do not follow that**: they lay the ball up to 1.7 m shorter or 1.4 m farther, three always at the same length.
- **When:** `blendStartAfterFrame` counts from the end of the motion, not from the touch.
- **How long it binds him:** as long as the motion asks, and longer the poorer his Ball Control, up to a limit after the last touch.

## Proof

`pes_match_check` ([developing](../../../docs/developing.md)) in two stretches, and a development harness (not in the repository) that changes what PES's
functions read and compares the whole memory of the match: 857,973 changed states, every special motion among them, 0 differ, every line ran. 9,000 frames
of two stretches are the same with PES's functions and with these, byte for byte.

Not known: what PES tells apart by the fields +0x6C (14 or not) and +0x70 (1 or not) of the plan of a trap.
