# Who marks whom

Without the ball a computer team pairs its men with opponents and orders them to MARK. PES does it in passes. Written by hand here: the run that gives the
orders (`0x140534A20`, every frame), the step inside it (`0x1405346E0`) that calls the passes and hands an opponent from one man to another, the back line's
depth (`0x140531260`), who may mark at all (`0x140531490`), the list of who needs a marker (`0x1405325E0`), the plan's man marks (`0x14052F4F0`), the set
pieces (`0x140530320`) and the two passes that pair the other listed opponents (`0x14052F720`, `0x140532F70`). The man at the carrier is
[defender_press](../defender_press/README.md). With it, every pass of the marking is written by hand. What the passes ask before they give or move an opponent is in [marking_needs](../marking_needs/README.md).

| file | holds |
|---|---|
| `numbers.hpp` | the numbers |
| `orders.cpp` | the run: forget, order the opponents, have them paired, give the orders |
| `handover.cpp` | the passes in their order, then the wait for a change |
| `needs.cpp` | how deep the back line stands, and which opponents need a man |
| `may_mark.cpp` | which of ours may be given a man |
| `plan.cpp` | the men the plan sets to man marking |
| `set_pieces.cpp` | who takes whom at a corner or a free kick by our box |
| `continuity.cpp` | a listed opponent goes back to the man who had him, or to a nearer free one |
| `pairing.cpp` | the rest get the nearest man in reach, who may be taken off another opponent |
| `marking.hpp` | PES's record of the marking |
| `pes_adapter.cpp` | PES's calls |

## The rules

- Nobody is marked with marking switched off in the settings, out of open play before a kick-off, and late in a stoppage's placing: every mark is taken back.
- With the ball ours, only a set piece being taken keeps marks, those the set piece names.
- **Who may mark:** a man of ours on the pitch, not the keeper, without a mark already this frame, unless he stands in a free kick's wall, is left up for the
  counter by the plan, covers the goal, is held by a stoppage or by his motion (a fall, a tumble), takes the throw-in or the free kick, is kept up at a free
  kick in our half, or has been told to pass and go. With the ball ours only the centre backs and full backs may, and at our goal kick not one within 5 m of his
  place in the formation (7 m if he marked last time).
- **Who needs a marker** (the most advanced first): men near the way from the ball to our goal when far up from the last line (far up, only with a press or
  tight marking); nobody farther across from the ball than twice (half the box's width and 4 m), about 48 m, but near our box or tightly marked; a man
  well behind the back of the man on the ball is left while few are pressing. A man marked before is held on to longer (deeper, wider, more angle). What each `defenceMark.o` setting does:
  [the atlas](../../../docs/atlas/defenceMark.md).
- The opponents are taken in order of how far they are toward our goal a sixth of a second on; at a corner as they are numbered; a man who comes short for a
  throw-in first of all.
- **A change waits.** A man given a new opponent is told only after up to 60 frames: the better he plays with the captain (the fit of their positions), the
  shorter; above 50 of 99 at once. A man who takes over his own opponent of last time is not made to wait.
- A man with nobody to mark gets the cover order that waited behind his mark, or has the mark taken back.
- **The plan's man markers** take the nearest opponent before anybody else is paired, not the man taking a restart or the second man by the ball. One already
  marking keeps last frame's.
- **At a set piece** our free men are ranked in the air (height, jump and heading), and so are theirs to be picked up (100 more for the men tight marking
  names). The opponents the set piece singles out come first: their marker of last time, else the nearest of ours, leaving men with other work and our best four
  in the air. The man on the ball is placed last of these, by a man who marked nobody last time. The others are then paired best against best, with their taker
  moved down to fourth in their ranking, or last.
- **Last time's man keeps his opponent** at once while the other side is moving the ball (a kick, a long pass, a cross in the air, a corner, a fresh touch).
  Otherwise a free man nearer to him may take him over, if he is not pressing or delaying and the old man is free to hand him on.
- **Nearest first.** Each opponent left goes to the nearest of ours within reach; the reach grows for forwards just after the ball changes, for the man on the
  ball, and at a free kick has no limit. A man with an opponent of his own leaves him only when this one suits better; the one left is placed next, and the man
  is not moved again for 0.1 s.

## Odd, and kept

- With nobody known to have marked an opponent before, PES takes the team's first man for him: he alone is then told at once.
- At a set piece, one of ours left out of the ranking has the mark on **their** man of the same number forgotten.
- After the best-against-best pairing PES takes men off the list by their place in the ranking, not by their number.
- In a mode not known here (an object at the match's `+0x3B0` says so; OPEN), the set piece ranks their men by the match's analysis instead of their abilities.
- Checks that cannot fail are left out: the team's level (every level marks, by its table), two more on the ball and the target's number; in the two pairing
  passes, those on the range of the opponent's number and of the list's index, and one branch of `0x140532F70` that no state reaches.
- `0x140532F70` asks one question (`0x140A63950`) whose answer nothing uses; it is not asked.

## Proof

PES's own functions and these run on the same state in `pes_match_check`, which compares every written byte of the marking record, the team's orders, their
history and places and the marks.

- Five matches, 0 differ: teams 711 against 701, seed 5, 9000 frames (level 6, and again with `--level 0`), 701 against 702, seed 3, 20000 frames (level 6,
  and again with `--level 5`), and seed 7, 9000 frames with `--level 2`: `0x140534A20` 2762, 2525, 13397, 12994 and 2762 calls, each of the passes 2053, 1106,
  8848, 8735 and 2053.
- Made-up situations put into four of those matches (marks and orders, waits, the record, the match's state and last event, positions, lines, the men's
  motion, pads, ratings, the marking table, free kicks, corners and restarts): 17496 calls of `0x140534A20`, 0 differ, with the passes compared inside; and
  20128 calls each of `0x140531490`, `0x14052F4F0` and `0x140530320` alone, with the record, the list, orders, roles, restarts, the plan's bits and the set
  piece's men made up, 0 differ. With them every line ran (gcov: `orders.cpp` 80 of 80, `handover.cpp` 46 of 46, `needs.cpp` 130 of 130, `may_mark.cpp` 38 of
  38, `plan.cpp` 26 of 26, `set_pieces.cpp` 135 of 135, `continuity.cpp` 149 of 149, `pairing.cpp` 128 of 128, `pes_adapter.cpp` all; the headers hold no
  code). The harness is not kept in the repository.
