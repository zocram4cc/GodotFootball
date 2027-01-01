# The thought of a cross

One thought of the man on the ball (PES's function `0x142129590`), when his plan asks for it.

1. Only in the other half, from where a cross can come (a flag of what he sees), facing within 130 degrees of the middle of the pitch.
2. Nobody of theirs within 5 m ahead of the ball towards the goal.
3. With the ball at his feet, or meeting it with an opponent within 4 m of it when he can play it.
4. The man is [the tallest of those who may get it](../cross_mate/README.md) (`0x142125AB0`). The answer is a cross to him.
5. **To his head** when an opponent within 10 m who marks him is 10 (cm, INF) shorter than him.
6. Else **into space** when he will be within 30 m of the ball, at most 8 m farther up than the crosser, and the crosser's own pass into space is
   not blocked (PES asks by the crosser's number where the mate's belongs).

`cross.hpp` is the rule, `pes_adapter.cpp` where PES asks and what it reads.

## Proof

`pes_match_check`, 0 differ in four matches (711v701 seed 5 and 701v702 seed 3 at level 5, 711v701 seed 5 at levels 0 and 2, stock values;
19,178 calls, with made-up situations), every line run. Two whole matches (45,727 and 38,821 frames) with it are the translated ones in every
byte of every frame but the clock of the frame (1-1-27).
