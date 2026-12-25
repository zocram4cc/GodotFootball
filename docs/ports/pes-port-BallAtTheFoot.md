# The ball at the foot, by hand: where it stands

The part of PES's match around the first touch, the dribble, who has the ball and the contest for it, rewritten as C++ one can read. Stand: 25 December.

## Done and wired in

| module | what it decides | PES's functions |
|---|---|---|
| [dice](../../src/pes/dice/README.md) | what is left to chance in what a man does | 1406E6BF0 1406EAA10 1406EBF30 |
| [trap_error](../../src/pes/trap_error/README.md) | how a first touch goes wrong | 1408614C0 |
| [trap_target](../../src/pes/trap_target/README.md) | how far ahead it goes, when it is there, how long it binds him | 14084BBD0 140862370 140798390 |
| [ball_owner](../../src/pes/ball_owner/README.md) | which team has the ball | 1404FE9C0 |
| [trap_permission](../../src/pes/trap_permission/README.md) | whether a man may take the ball now | 1409FA720 1409F9600 |

Shared by them: `src/pes/touch_memory.hpp` (the match around the ball), `src/pes/trap_memory.hpp` (the man who traps, PES's file `trap.o`), and `dice.hpp`,
`pes_math.hpp`, `bands.hpp`, which came with the kick modules.

The layer must hold these ten functions as replaceable ones; until it does, the program links only against a private copy of the layer in which they are weak.

## Not proven

- **No whole match has been compared**, only stretches of 3,500 to 4,500 frames. This is the first thing to do.
- `trap_error` and `trap_target` are rare: 9 and 9 real calls in the stretches of their proof. Their proof rests on the changed states.

## Next: the choice of the first touch

`1409F8A50` (which first touch: a stop, a turn, on into a kick), with `1409FBCE0` (may he turn with it right after an opponent's touch), `1409FA0B0` (the
touch of a man who intercepts), and the entries `1409F8220`, `1409FA400`, `1409FA520`. What they do is described in
[pes-re-receiving](../re/pes-re-receiving.md), sections 3 and 4. `1409FBCE0` is the smallest and stands alone:

- it does nothing when `busyTrapControl.use` is off, for a pass of his own side unless `checkMyBallPass` is on, after his own touch, and after the events 6 and 7;
- it counts within `busyTime` after the last event and for a ball of 3.75 m/s or faster;
- the turn allowed is `runTrapStopTurnAngle` if his way lies within 45 degrees of where he looks and the square of his movement is above 2361.96, else
  `stopTrapStopTurnAngle`. His movement is in metres a tick, so nobody reaches that (INF: a wrong unit of PES's; it would make `stopTrapStopTurnAngle` hold always);
- more than that: the touch becomes a stop (kind 0); within it a touch of kind 4 becomes kind 3.

`src/pes/trap_memory.hpp` has the constants of it already (`Constants::busy`).

Then, in this order: the dribbling touches (`1407BB400` the sharpest turn into a sprint and `1407F9FC0` how late he may change his mind are small and stand alone;
`1407A4D30`, `1407B05F0`, `1407AD150`, `1407A3A30`, `1407AA4E0`, `1407D8290` are long), and the contest of two men (`140844CB0`, `140842D20`, `140844540`).
What is known of them: `docs/atlas/dribble.md` and `docs/atlas/contact.md` on branch `Dt18Atlas`, [pes-re-contact](../re/pes-re-contact.md).

`140457070` (who is on the ball) is not a candidate as it stands: it drives some twenty other functions that write all over the analysis, so what it writes cannot
be declared. Its two loops at the start and the end could be cut out only with the translator's help.

## How the proof is done

Besides `pes_match_check` a development harness takes the place of `pes_check.cpp`. For each real call it runs PES's function with the read log of
`PesMem` on, changes one to four of the words it read, keeps changes that lead to a new path, runs both sides from the same state and compares every page of
the match's memory they touch (through `mprotect`), the registers and the answer. Words that hold only certain values are kept to them: a side is 0 or 1, a player 0 to
21, an action one of PES's 94. Two traps met on the way:

- **Read all arguments before the first call of a PES function:** the call leaves other things in the registers.
- **Ask PES only what its own function asks, when it asks it:** abilities are guarded, and a needless question can fail where PES's function had already returned.
