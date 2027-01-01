# The goalkeeper's long pass

One thought of the goalkeeper with the ball (PES's function `0x142133120`): a high pass to a mate.

- **Urgent:** the nearest opponent within 15 m of him, both placed a quarter second on, or the ball in his hands or at his feet for 3 s.
- He keeps the mate he picked. To pick one (`0x142132020`, translated): at once when urgent; else with the ball for more than a second, and after
  2.5 s or when a flag of what he sees says so (OPEN).

## Proof

`pes_match_check`, 0 differ in four matches (711v701 seed 5 and 701v702 seed 3 at level 5, 711v701 seed 5 at levels 0 and 2, stock values;
1,210 calls, with made-up situations), every line run. Two whole matches (45,727 and 38,821 frames) with it are the translated ones in every byte of
every frame but the clock of the frame (1-1-27).
