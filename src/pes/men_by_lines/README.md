# Which men make each line, and in what order

Every logic frame PES draws the shape of one team for play or for a stoppage (`0x1405EC600`). Before it places anyone it lists the team's men by
line. This module is that step, written by hand in place of the translated functions.

| PES's function | what it decides |
|---|---|
| `0x1405F9CD0` | who is defence, midfield and attack; each line from left to right; how many of each line are on the pitch |
| `0x1405F6380` | which of two men of a line comes first |

## The rules

- A man's line follows from what the coach wants him to be there (his kind): 3 to 6 midfield, 7 to 9 attack, every other kind defence. Kind 0, the
  goalkeeper, is in no line. A team without a goalkeeper puts eleven men into the lines; a line can hold all of them or none.
- A man sent off stays in the list and in the line's count of men; only the line's count of men on the pitch leaves him out.
- Within a line the men stand by their place across the pitch in the formation (after men have changed places), measured from the line's left edge.
  Of two who are level, the one with the higher kind comes after. Of two level men of the same kind PES's comparison says of each that he comes
  first, so their order is whatever PES's sort (`qsort`, `0x141E53540`, run as PES has it) makes of that.

## Files

`pes_adapter.cpp` holds the rules and reads and writes PES's memory; `numbers.hpp` the two numbers. The list itself is `shape::MenByLines` in
`../team_shape.hpp`.

## Proof

- `pes_match_check`, both functions beside PES's at every call, 0 differ: two ordinary matches (711-701 seed 5, 701-702 seed 3) and two with
  `--freehand 1` and nonsense formations (eleven forwards and no goalkeeper against ten defenders; eleven on one spot against eleven goalkeepers).
  4268, 4268, 3772 and 3678 sorts; 277970, 275691, 366084 and 169527 comparisons. Lines of every size from none to eleven occurred.
- What matches do not reach (made-up kinds below 0 and above 9, men off the pitch, places that are level or not a number, the unwritten bytes) was
  reached by a harness, not kept in the tree: beside every real call, the same call on made-up men, both sides compared, everything put back.
  As many calls again in each of the four matches, 0 differ.
- Whole matches (711-701 seed 5, 35772 frames; 701-702 seed 3, 62397 frames) played by `pes_match` with these functions and by the binary before
  are the same in every byte of every frame, but for the time the frame took and the program's commit (`MatchDebug`).
