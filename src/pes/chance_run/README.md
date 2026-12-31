# The chance run: what it is worth, and when it stops

A chance run is PES's forward run into space (action `0x1E`), one of the runs the [manager](../runs/README.md) offers. Two of its four functions are
written by hand here; who may make one (`0x140606CD0`) and where to (`0x140602600`) are still translated.

## Who sets off first (`0x140606060`)

The [run choice](../run_choice/README.md) takes men from the highest worth down. A man with nowhere to go is worth 0. Every other man is worth
100 plus how far forward he is, in metres along the way his side attacks: **the most advanced man runs first**. The one exception is the kind of run
of which only one starts at a time (`0xE`), whose base comes from `0x1406065B0`.

With the worth his record gets the kind of run it would be, by what the mask noted about him (`+0x288` to `+0x2C4` of the run's object). What the
kinds and their flags mean is OPEN.

## When it stops (`0x140607A60`)

In this order: he stops if somebody takes him on a pad; if he has the ball (and is not trapping it); if `0x140A51320` of the match's AI is above 1
while he takes a pass. Else he goes on for at least 0.2 s from the start, and goes on if his think holds `0x13` (`+0xC0`, OPEN). Else the rule
shared with the counter, second-line and line-break runs decides (`0x140688C00`, still translated).

## Proof

- `pes_match_check`, 0 differ: 711-701 seed 5, 701-702 seed 3 and 702-732 seed 7 with `--freehand 1` and nonsense formations. Worth 582, 909 and
  1256 calls; stop 167, 377 and 276.
- Every line ran in a comparison (gcov), and both ways of every condition of the module; only the guard for a player number past the 22nd (shared
  `NumberOf`) is never false, as such a man does not exist. A harness, not kept in the tree, added made-up notes, targets, states, pads, motions,
  actions and ages beside the real calls: 0 differ.
- Whole matches in every byte of every frame, `pes_match` against the binary of `be51d8a55`: 711-701 seed 5 and 701-702 seed 3. Only the frame's
  computing time (`+0x2115c`) and the commit in `MatchDebug` differ.
