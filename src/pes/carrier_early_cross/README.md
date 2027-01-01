# The thought of an early cross

One thought of the man on the ball (PES's function `0x14212A2D0`), when his plan asks for it.

1. He must be where a cross can come from (a flag of what he sees). Without the ball at his feet: the nearest opponent within 10 m of it.
2. **Run on first** when the way up from the ball is free (a 50 degree cone along his team's heading, to 5 m short of the goal) and he has room where
   he runs to.
3. **Who crosses early:** a team that wants it (a flag of the team), the team order Centring Targets, a team that builds up with long passes, the
   skill Pinpoint Crossing or the Early Crosser style.
4. PES finds the man for the cross (`0x142125BB0`, translated); without the ball at his feet he must not be within 2 m of it.

`early_cross.hpp` is the rule, `pes_adapter.cpp` where PES asks and what it reads.

## Proof

`pes_match_check`, 0 differ in four matches (711v701 seed 5 and 701v702 seed 3 at level 5, 711v701 seed 5 at levels 0 and 2; 1,980 calls, with
made-up situations), every line run. Two whole matches (45,727 and 38,821 frames) with the ten thoughts written so far are the translated ones in
every byte of every frame but the clock of the frame (31-12-26).
