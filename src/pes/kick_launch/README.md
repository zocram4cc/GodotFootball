# What becomes of the kick

NOT PROVEN and not wired in: `CMakeLists.txt` has no line for it. It is to replace `0x1408397A0`; `kick_contact/README.md` shows where that stands.

State of `pes_match_check` with `launch.inc` (random kicks), before the last two changes: of the first 1,041 kicks three were reported.

| report | cause | state |
|---|---|---|
| the last bit of the ball's rise, once | `Strays` multiplied in another order than PES (`0x14083A622`) | changed, not run |
| he loses his balance with PES's and not with ours, once | `ActionMayStagger` left out the third argument, 16 (`0x14083A903`) | changed, not run |
| "PES also writes" four bytes, twice | PES's change of clip (`0x1406F0F70`) writes to an object that the check is not told of, INF the one at the kicker's +0x3AE8 | open: add it to `PES_REPLACE`'s list |

To go on: add `src/pes/kick_launch/{course,strike,pes_adapter}.cpp` to `CMakeLists.txt`, make `0x1408397A0` replaceable in the layer, run the check, then compare
stretches of a match with and without it.
