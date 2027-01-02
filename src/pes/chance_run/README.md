# The chance run: where to, what it is worth, when it stops

A chance run is PES's forward run into space (action `0x1E`), one of the runs the [manager](../runs/README.md) offers. Three of its four functions are
written by hand here; who may make one (`0x140606CD0`) is [chance_who](../chance_who/README.md).

## Where he goes, and which kind of run it is (`0x140602600`)

A tree over builders of places (one of them, the plain place `0x14059F9A0`, is still PES's); the first that finds one wins and notes the kind:

1. a first case of its own (`0x14060A750`);
2. the man who already set off goes on; three named men stay as they are;
3. with the limit of chance runs full, only one search that may put a runner out;
4. two named men have places of their own, one of them beside the ball, 6 m across to the ball's side;
5. a man who is pulling away, then a few special searches; the general search (for a place scoring enough, `spaceRun.o`) unless
   `0x14060A4D0` says no;
6. by one byte of the analysis (`+0x24D38`, OPEN): further kinds, among them one for a ball out wide and one for a ball in the middle, and two
   with no place at all, each for one man at a time.

With nothing found the man has nowhere to go and is worth nothing.

## Who sets off first (`0x140606060`)

The [run choice](../run_choice/README.md) takes men from the highest worth down. A man with nowhere to go is worth 0. Every other man is worth
100 plus how far forward he is, in metres along the way his side attacks: **the most advanced man runs first**. The one exception is the kind of run
of which only one starts at a time (`0xE`), whose base comes from `0x1406065B0`.

With the worth his record gets the kind of run it would be, by what the mask noted about him (`+0x288` to `+0x2C4` of the run's object). What the
kinds and their flags mean is OPEN.

## When it stops (`0x140607A60`)

In this order: he stops if somebody takes him on a pad; if he has the ball (and is not trapping it); if `0x140A51320` of the match's AI is above 1
while he takes a pass. Else he goes on for at least 0.2 s from the start, and goes on if his think holds `0x13` (`+0xC0`, OPEN). Else the rule
shared with the counter, second-line and line-break runs decides (`0x140688C00`, [run_stop](../run_stop/README.md)).

## Proof

- Where he goes: 0 differ, 582, 909 and 1256 calls; all its lines and both ways of its conditions ran, with the builders' answers made up by a
  harness (34920, 54540 and 75360 calls, 0 differ). The other two below were proven before it was added.

- `pes_match_check`, 0 differ: 711-701 seed 5, 701-702 seed 3 and 702-732 seed 7 with `--freehand 1` and nonsense formations. Worth 582, 909 and
  1256 calls; stop 167, 377 and 276.
- Every line ran in a comparison (gcov), and both ways of every condition of the module; only the guard for a player number past the 22nd (shared
  `NumberOf`) is never false, as such a man does not exist. A harness, not kept in the tree, added made-up notes, targets, states, pads, motions,
  actions and ages beside the real calls: 0 differ.
- Whole matches in every byte of every frame, `pes_match` against the binary of `be51d8a55`: 711-701 seed 5 and 701-702 seed 3. Only the frame's
  computing time (`+0x2115c`) and the commit in `MatchDebug` differ.

`loose_ball.hpp`, `loose_ball_adapter.cpp`: who runs onto the ball just played (`0x140602B20`). UNPROVEN: not built, not compared.

`turning_carrier_adapter.cpp`: 0x140605180 by hand. UNPROVEN: not built, not compared.

`plain_place_adapter.cpp`: 0x14059F9B0, the place of a run already decided on. UNPROVEN: not built, not compared.
Several of the builders of places and the first case are written by hand in [chance_worth](../chance_worth/README.md) (unproven).
