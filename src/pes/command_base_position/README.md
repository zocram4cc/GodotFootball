# The command of BASE_POSITION

The maker ([command](../command/README.md)) of the action most men have most of the time, holding their place (PES's function `0x140A39A80`). It
keeps a stage, moves it on, and then lets PES's shared maker (`0x1405141F0`, translated) write the command.

- **While play waits** for a restart, a man who passes PES's check for it and has no task gets stage 5; a second time, if a free kick's note is not
  set, stage 9.
- **In play** the stage moves on: 2 to 6 and 7 to 8 once two numbers of the match are zero; 5 to 9 after a free kick's note, when the last event has
  no kind; 9 to 7 or 2 (with a task) or to 4; anything else to 9 in one motion of his body.

`base_position.hpp` is the rule, `pes_adapter.cpp` where PES asks.

## Proof

UNPROVEN: not built, not compared

## Open

What the stages make the shared maker do; PES's check `0x140A3A690`; the three numbers of the match (+0x1544, +0x1548, +0x154C).
