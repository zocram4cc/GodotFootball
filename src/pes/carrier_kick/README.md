# The man in the middle of a kick

While his kick is under way the man at the ball thinks of nothing else ([carrier_think](../carrier_think/README.md)) but this (PES's function
`0x14210DD60`):

1. **Break it off?** When a flag says he may, and PES finds a reason (`0x142110840`, translated), he carries the ball the way he moves instead.
2. **Change it.** With the ball in the other half, in a long pass's motion, having chosen a cross or a long ball: if a through pass into space has come up
   meanwhile (and is old enough to act on), he plays that instead.
3. Else the kick goes on by itself: no command.

`kick.hpp` is the rule, `pes_adapter.cpp` where PES asks and what it reads and writes.

## Proof

`pes_match_check`, 0 differ in four matches (711v701 seed 5 and 701v702 seed 3 at level 5, 711v701 seed 5 at levels 0 and 2, stock values;
13,527 calls, with made-up situations), every line run. Two whole matches (45,727 and 38,821 frames) with it are the translated ones in every byte of
every frame but the clock of the frame (1-1-27).

## Open

When PES lets him break a kick off, and what it then looks for.
