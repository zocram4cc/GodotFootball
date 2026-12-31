# The thought of a safe pass

When the man on the ball wants to be rid of it (PES's function `0x14212B520`). He thinks of it when his plan asks for it
([carrier_list](../carrier_list/README.md)); which of his thoughts he then acts on is [carrier_choice](../carrier_choice/README.md)'s.

| file | holds |
|---|---|
| `safe_pass.hpp` | the rules, with every number and its meaning. No address of PES's in it |
| `pes_adapter.cpp` | where PES asks, what the rules read of its match, and the answer written back |

1. **Is he pressed?** Always when he is in danger. Else: an opponent in his first ring, or more than one in the second, or one in the third while
   he faces more than 135 degrees from where he is going.
2. Not in danger: if the way from him to the goal is free (an 80 degree cone, 3 m wide, as far as the goal), there is nothing to be safe from.
3. Pressed, he sends the ball **into space** to a mate, if PES finds one (`0x142128490`, translated).
4. Else he passes **to the feet** of the mate PES picks (`0x142126B70`, translated), as a one-two when the mate can run on and give it back
   ([carrier_one_two](../carrier_one_two/README.md)).

## Proof

`pes_match_check`, 0 differ in four matches (711v701 seed 5 and 701v702 seed 3 at level 5, 711v701 seed 5 at levels 0 and 2; 13,392 calls, with
made-up situations), every line run. Two whole matches (45,727 and 38,821 frames) with the ten thoughts written so far are the translated ones in
every byte of every frame but the clock of the frame (31-12-26).

## Open

What the two translated choices of a mate weigh, and what rules a safe pass out (a byte of his view, +0x31C0).
