# The man at the ball: his plan step

Before the man at the ball thinks of a pass or a shot he makes a plan for where the move goes, and asks whether the way there is open.
`plan_step.hpp` is that step in PES's order; `pes_adapter.cpp` puts it in the place of PES's function `0x14211D710`.

1. A man a human steers makes no plan.
2. His plans are prepared, one is chosen ([carrier_plan](../carrier_plan/README.md)), and the chosen one says where the next step goes.
3. **Is the way there open?** He looks in a cone of 60 degrees from where he stands towards that place, a third of the distance long but at least
   6 m and at most 15 m. The way is open when there is at most one opponent in the cone, at most one presses him, his motion is not one of a man
   being jostled, and it is not the case that he has the shot-from-the-middle plan while already in front of goal and in range.

## Proof

`pes_match_check`, 0 differ in two matches (711v701 seed 5: 17,832 calls, 701v702 seed 3: 13,972); every line ran, the human's man and the
shot-from-the-middle plan in made-up situations. Two whole matches (35,772 and 62,397 frames) with it are the translated ones in every byte of
every frame but the clock of the frame and the build's commit (31-12-26).

Its calls of translated functions run at PES's stack depth (`CallFromPesFrame`): with them 32 bytes deeper, a later function of PES's read
other leftovers on the stack and one float of the brain came out different.

## Open

- The last value PES gives its cone (1) has no known meaning.
