# Who asks for it

One thought of the man on the ball (PES's function `0x14212B230`), on every list of thoughts: play to a man who calls for the ball.

1. While a restart waits for its taker, only he may answer (at a free kick also a second man, while the taker is busy with it); never at a
   kick-off or a penalty.
2. He goes through the men his side's analysis keeps for this, in its order, and takes the first who **asks** and could have the ball
   ([carrier_passes](../carrier_passes/README.md)). While a restart waits, a man no human steers counts too, and one who is off the pitch or
   offside for now.
3. He passes the way that man wants it (to his feet, high, ...); "any way" is worked out by PES's `0x142124FC0` (translated).

`asked_for.hpp` is the rule, `pes_adapter.cpp` where PES asks and what it reads.

## Proof

`pes_match_check`, 0 differ in four matches (711v701 seed 5 and 701v702 seed 3 at level 5, 711v701 seed 5 at levels 0 and 2; 71,532 calls, with
made-up situations), every line run. Two whole matches (45,727 and 38,821 frames) with the ten thoughts written so far are the translated ones in
every byte of every frame but the clock of the frame (31-12-26).

## Open

What makes a man ask, and what a byte of the man's own record (+0x58) that stops him answering means.
