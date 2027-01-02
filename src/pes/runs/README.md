# Who runs without the ball: the manager

Every other logic frame, for each team in turn, PES's run manager (`0x140525530`, called by the team's tick) stops the runs that are over and lets
each kind of run pick its men. The [diagonal run](../diagonal_run/README.md) is written by hand too. This module is that manager and the limits it builds (`0x140600E40`), written by hand. The kinds of run themselves (overlap, post play, diagonal run, ...) are in their own modules: each is an object in the manager with a table of functions, and the
manager calls them as PES does.

## The rules

- **The man the runs are measured from**: the man on the ball; with nobody, the team's man (`+0x78`), else the analysis's.
- **The limits** are built anew when that man or the team's attack level changes. They say how many of one kind of run may be under way:
  - from `selectorVision.o` (dt18), by the attack level (0 to 4), and one level higher when the man on the ball has playing style 9 (Classic
    No. 10, INF) active at his position, and for chance runs also when `0x140A63680` says so (it looks at the coach's orders);
  - overlaps are not in the file: none at level 0; one without the order Attacking Full Backs when a grade of the man on the ball is below 2;
    otherwise one at level 1 and two above;
  - one post play;
  - the coach's Tiki-Taka leaves no second-line run and nobody pulling away, and one chance run;
  - the team's flag `+0xB6EA` (OPEN) makes the counter runs 5;
  - the match's level (`0x140A604D0`, table `0x142645A40`, rows `0x0E` to `0x11`) takes away second-line and chance runs, counter runs, diagonal runs,
    and line breaks with pulling away; counter runs come from Professional on.
- **Timers** of each man: 2 s from the moment he sets off, counted down once he has stopped, forgotten when the ball is coming to him; 0.3 s for one
  who has pulled away.
- **Stopping**: each kind, for the men doing it: off the pitch or steered by hand, he stops; else the kind's own test (`+0x18`) says whether he goes
  on. A man whose role keeps him (`+0xB774` = `0x22`) is left alone.
- **Line break and pulling away never happen.** Their objects answer "who may" with `0x140421F40` (nobody) and nothing else puts a man on `0x20` or
  `0x2F` ([the proof](../../../docs/atlas/selectorVision.md#why-two-of-them-do-nothing)). Their limits are built like the others and used by nobody.
- **Picking**: each kind in the order PES registers them (overlap, chance, counter, second line, line break, diagonal, ...), with its limit; who
  comes first has the first choice.

## Files

`runs.hpp`: the numbers and the rules that need no look at the match. `pes_adapter.cpp`: PES's memory and calls.

## Proof

- `pes_match_check`, 0 differ: 711-701 seed 5, 701-702 seed 3, 702-732 seed 7 with `--freehand 1` and nonsense formations. `0x140525530` 2221, 2221
  and 1973 calls; `0x140600E40` 2846, 2923 and 2639.
- Every line and both ways of every condition ran in a comparison (gcov). What matches do not reach was reached by a harness, not kept in the tree:
  beside every real call, two more of the manager and forty of the limits on made-up orders, levels, styles, difficulty, timers, states, roles, men off
  the pitch or steered by hand, missing selectors; both sides compared, everything put back: 0 differ in all three matches.
- Whole matches in every byte of every frame, `pes_match` with these functions (and the tree's others) against the binary of `be51d8a55`: 711-701
  seed 5 (35772 frames) and 701-702 seed 3 (62397 frames). Only the frame's computing time (`+0x2115c`) and the commit in `MatchDebug` differ.

`priorities.hpp`, `priorities_adapter.cpp`: the men's priorities by skills and styles (`0x140601110`) and the extra chance run (`0x140A63680`). PES's tables give each man one number for each of 126 rows of runs; a skill or a playing style may speak about any of them.
UNPROVEN: not built, not compared.
