# The goalkeeper's short pass

Which mate it is: [keeper_mate](../keeper_mate/README.md).

One thought of the goalkeeper with the ball (PES's function `0x1421333F0`): with little room, or after a second with the ball at his feet, a pass to
the feet of the mate PES finds (`0x142132660`, translated).

## Proof

`pes_match_check`, 0 differ in four matches (711v701 seed 5 and 701v702 seed 3 at level 5, 711v701 seed 5 at levels 0 and 2, stock values;
1,208 calls, with made-up situations), every line run. Two whole matches (45,727 and 38,821 frames) with it are the translated ones in every byte of
every frame but the clock of the frame (1-1-27).
