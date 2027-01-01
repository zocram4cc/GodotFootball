# The thought of playing a high ball first time

One thought of the man on the ball (PES's function `0x142129BE0`), on every list of thoughts: meeting a ball, play it on to a mate at once.

1. Not while his motion traps the ball; only when he meets it.
2. The ball is above his height and 10 cm. Lower, only with an opponent within 5 m of it (now and where he heads) and nothing in his view of the
   goal ruling it out.
3. **To whom:** of the mates his side lists by him, those who are not the goalkeeper, can have it and have a pass to their feet: at least 15 m from their goal,
   within 30 m of it only with no opponent within 10 m; not within 3 m of the ball in a sixth of a second. The one nearest the ball in half a second.
4. A mate who runs forward (within 80 degrees of the team's heading) gets it **into space** if he is already on his way, or nothing stands in a lane
   ahead of him; as a one-two if the two can. Else to his feet.

`high_ball.hpp` is the rule, `pes_adapter.cpp` where PES asks and what it reads.

## Proof

`pes_match_check`, 0 differ in four matches (711v701 seed 5 and 701v702 seed 3 at level 5, 711v701 seed 5 at levels 0 and 2, stock values;
52,704 calls, with made-up situations), every line run. Two whole matches (45,727 and 38,821 frames) with it are the translated ones in every
byte of every frame but the clock of the frame (1-1-27).
