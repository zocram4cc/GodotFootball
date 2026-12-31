# Who marks whom

Without the ball a computer team pairs its men with opponents and orders them to MARK. PES does it in passes. Written by hand here: the run that gives the
orders (`0x140534A20`, every frame), the step inside it (`0x1405346E0`) that calls the passes and hands an opponent from one man to another, the back line's
depth (`0x140531260`), the list of who needs a marker (`0x1405325E0`), and the two passes that pair the listed opponents (`0x14052F720`, `0x140532F70`). The
first pass, the man at the carrier, is [defender_press](../defender_press/README.md); **the plan marks (`0x14052F4F0`) and the set pieces (`0x140530320`)
are still translated**.

| file | holds |
|---|---|
| `numbers.hpp` | the numbers |
| `orders.cpp` | the run: forget, order the opponents, have them paired, give the orders |
| `handover.cpp` | the passes in their order, then the wait for a change |
| `needs.cpp` | how deep the back line stands, and which opponents need a man |
| `continuity.cpp` | a listed opponent goes back to the man who had him, or to a nearer free one |
| `pairing.cpp` | the rest get the nearest man in reach, who may be taken off another opponent |
| `marking.hpp` | PES's record of the marking |
| `pes_adapter.cpp` | PES's calls |

## The rules

- Nobody is marked with marking switched off in the settings, out of open play before a kick-off, and late in a stoppage's placing: every mark is taken back.
- With the ball ours, only a set piece being taken keeps marks, those the set piece names.
- **Who needs a marker** (the most advanced first): men near the way from the ball to our goal when far up from the last line (far up, only with a press or
  tight marking); nobody farther across from the ball than twice (half the box's width and 4 m), about 48 m, but near our box or tightly marked; a man
  well behind the back of the man on the ball is left while few are pressing. A man marked before is held on to longer (deeper, wider, more angle). What each `defenceMark.o` setting does:
  [the atlas](../../../docs/atlas/defenceMark.md).
- The opponents are taken in order of how far they are toward our goal a sixth of a second on; at a corner as they are numbered; a man who comes short for a
  throw-in first of all.
- **A change waits.** A man given a new opponent is told only after up to 60 frames: the better he plays with the captain (the fit of their positions), the
  shorter; above 50 of 99 at once. A man who takes over his own opponent of last time is not made to wait.
- A man with nobody to mark gets the cover order that waited behind his mark, or has the mark taken back.
- **Last time's man keeps his opponent** at once while the other side is moving the ball (a kick, a long pass, a cross in the air, a corner, a fresh touch).
  Otherwise a free man nearer to him may take him over, if he is not pressing or delaying and the old man is free to hand him on.
- **Nearest first.** Each opponent left goes to the nearest of ours within reach; the reach grows for forwards just after the ball changes, for the man on the
  ball, and at a free kick has no limit. A man with an opponent of his own leaves him only when this one suits better; the one left is placed next, and the man
  is not moved again for 0.1 s.

## Odd, and kept

- With nobody known to have marked an opponent before, PES takes the team's first man for him: he alone is then told at once.
- Checks that cannot fail are left out: the team's level (every level marks, by its table), two more on the ball and the target's number; in the two pairing
  passes, those on the range of the opponent's number and of the list's index, and one branch of `0x140532F70` that no state reaches.
- `0x140532F70` asks one question (`0x140A63950`) whose answer nothing uses; it is not asked.

## Proof

PES's own functions and these run on the same state in `pes_match_check`, which compares every written byte of the marking record, the team's orders, their
history and places and the marks.

- Four matches, 0 differ: teams 711 against 701, seed 5, 9000 frames (level 6, and again with `--level 0`), 701 against 702, seed 3, 20000 frames, and seed
  7, 9000 frames with `--level 2`: `0x140534A20` 2076, 2525, 11195 and 2762 calls, `0x14052F720` and `0x140532F70` 1281, 1106, 6681 and 2053 calls.
- Made-up situations put into the same matches (marks and orders, waits, the record, the match's state and last event, positions, lines, the men's motion,
  pads, ratings, the marking table, free kicks, corners and restarts): 4152, 2520, 5592 and 2760 calls of `0x140534A20`, 0 differ, with the passes compared
  inside (`0x140532F70` 3096, 1979, 8888 and 3249 calls). With them every line ran (gcov: `orders.cpp` 80 of 80, `handover.cpp` 46 of 46, `needs.cpp` 130 of
  130, `continuity.cpp` 149 of 149, `pairing.cpp` 128 of 128, `pes_adapter.cpp` 59 of 59; the headers hold no code). The harness is not kept in the
  repository.
