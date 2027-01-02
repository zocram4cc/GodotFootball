# The thought of the man at a restart

The thought without a name in PES's choice (kind 24, function `0x142135C50`): the man at a throw-in, goal kick, corner, free kick, penalty or
kick-off.

1. Only while a restart is on. He notes how long ago the event he waits for was.
2. **Is he ready?** PES has two tests that hold him back ([asked_more](../asked_more/README.md)). Alone at the ball only the first counts; at a free kick of two he waits when both
   hold. There each moves at his own step, and a flag of his
   own lets him go at once. A caller in the match may still send him on.
3. The kick of the restart's kind decides (each in [restart_kicks](../restart_kicks/README.md)); at a free kick also the second man's thought runs, at the others only the
   taker's.

`restart_kick.hpp` is the rule, `pes_adapter.cpp` where PES asks and what it reads.

## Proof

`pes_match_check`, 0 differ in four matches (711v701 seed 5 and 701v702 seed 3 at level 5, 711v701 seed 5 at levels 0 and 2, stock values;
4,078 calls, with made-up situations), every line run. Two whole matches (45,727 and 38,821 frames) with it are the translated ones in every
byte of every frame but the clock of the frame (1-1-27).
