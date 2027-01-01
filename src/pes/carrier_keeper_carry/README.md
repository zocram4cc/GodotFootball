# The goalkeeper carries the ball out

One thought of the goalkeeper with the ball (PES's function `0x142132E20`), the carry he keeps ready ([carrier_think](../carrier_think/README.md)).

- Only deep in his own box (10 m behind its line, seen from the middle) and within 30 m of his goal.
- PES ranks 32 directions (`0x1421334D0`, translated). He takes the first with a value up to 60, 15 m of room, and a spot 3 m that way with no
  opponent within 10 m of it and at most one mate.

## Proof

`pes_match_check`, 0 differ in four matches (711v701 seed 5 and 701v702 seed 3 at level 5, 711v701 seed 5 at levels 0 and 2, stock values;
1,158 calls, with made-up situations), every line run. Two whole matches (45,727 and 38,821 frames) with it are the translated ones in every byte of
every frame but the clock of the frame (1-1-27).
