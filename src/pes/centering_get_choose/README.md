# Who runs in for a cross (`0x14061CCC0`)

PES's choice of the men for the centering-get run (action `0x26`), which it sets off itself, not through the [manager](../runs/README.md). Written by
hand but for the run's own searches it asks (`0x14061C120`, `0x14061BC50`, `0x14061B590`, `0x14061B830`, `0x14061CB00`, `0x140617A10`,
`0x140617CA0`). When a man stops is [centering_get_stop](../centering_get_stop/README.md).

## When

In play, with the ball ours, a man of ours on it (`0x140A63020`, `0x140A4CA60`); not in the first 5 s after a ball event of kind 3 with `+0x1C` 5, nor
in the two frames after an event of kind 1 to 3 or 16.

## How many

As many as `0x140642D00` says (up to four). Those already on the run count, as do those of the three best ranked who are inside the pitch width of
the box and can take part; the men already listed are told again how to run.

## Who

The analysis ranks the side by the distance to the nearest opponent; 6 m are taken off a man for each of three things that count for him, and put on
for a midfielder or deeper within 18 m of the ball, or far out on the ball's side. Then down the list, a man must:

- be allowed: a concept of his (1) keeps him in, or the side lets him (with the box to be filled and enough men forward, any attacker);
- not be down, busy, or ordered to stay out; be free (`0x140643A30`) or have a way (`0x1405A8290`); not already too far forward;
- when the ball is not wide, not level with it across the pitch, and not on the far side of it beyond his own distance;
- unless the box is to be filled, be where a run makes sense: beyond the ball, near their line, or (a few at once) across from it;
- not be kept from it by a run that counts for more, or already be on this one;
- with instruction 1 given, not be a winger or side midfielder where `0x1406405C0` says no.

Two are sent at once; a third waits until the one behind him is known, so a better one further on takes his place.

## Proof

- `pes_match_check`, 0 differ, stock values: 711-701 seed 5 level 5 (1738 calls), 701-702 seed 3 level 0 (2221), 702-732 seed 7 level 2 with
  `--freehand 1` and nonsense formations (1586), 701-702 seed 3 level 5 (2218) and level 3 (1852).
- Every line ran in a comparison (gcov), with a harness, not kept in the tree, making up the other functions' answers and the situation: about 100000
  calls a match, 0 differ. Untaken are only guards that cannot fail (the list of four is full only when nobody more is wanted; player numbers past the
  22nd).
- Whole matches in every byte of every frame, `pes_match` against one built from 8941d4f7d: 711-701 seed 5 (44490 frames) and 701-702 seed 3 (43695
  frames). Only the frame's computing time (`+0x2115c`) differs.
