# How a player moves: what is written by hand, and what comes next

From a man's order (where to, how fast) to his step. State of 25 December.

## Done and proven

| module | PES's functions | what it decides |
|---|---|---|
| [running](../../src/pes/running/README.md) | `1406CBF70` `1406CBC10` `1406F99F0` `1406E66D0` `1406EAB00` `1406E9F90` `1406B9E80` `1406B9AA0` `1406B9E50` `1406BA030` `1406BA070` `1406E9F10` `1406BA180` | how fast he runs, how quickly he gets there, how he bends his run and leans |
| [avoidance](../../src/pes/avoidance/README.md) | `1405BC1F0` | of which mates he keeps clear, and by how much |
| [footwork](../../src/pes/footwork/README.md) | `1406B9B20` `1406B8DE0` | which of ten directions a turn counts as; the gait of an order |

The next layer has to make these sixteen replaceable. Shared: `src/pes/runner_memory.hpp` (the man on the move in PES's memory) and
`src/pes/ramp.hpp`.

## Order of the calls, each tick for each man

`1406B8340` (the update) → `1406B7560` turns his order into a request (`Request` in `runner_memory.hpp`) → `1406CBF70` pace → `1406BA180` curve →
`1406CBC10` lean → `1406BA900` chooses the motion by the step he is in (`Step`) → the motion is started. The order's fields at `+0x5C`, `+0x5C5`, `+0x5C8`
are gait, "the gait counts" and speed. What the steps do and their numbers: [pes-re-anim-select](../re/pes-re-anim-select.md) 2 and 3 (on Dt18Atlas
it is more complete).

## Next

1. `1406BA2F0`, the style of a run, then `1406D2030`, how a run begins (into src/pes/footwork).
2. Leaving a run, in PES's order: `1406CCD00` speeds up, `1406CDAF0` slows down, `1406D2F60` into a side step, `1406D2590` turns and stops, `1406D5D60`
   stops, `1406D6780` turns while running (the largest, 7.8 KB). After them `1406C0170`, which asks them one after the other.
3. `1406B7560` and `1406B8340`, then the steps' own functions (`1406C4C10`, `1406C14C0`, `1406C7400`, `1406C3470`, ...).
4. `140519550`, the gait of an order, and `1405BC950`, which holds a runner back at the offside line (ask who holds the offside line's positioning).

Not called in three stretches of play, so not to be written: `14094F790`, `1405BA6B0`, `1405BBAB0`, `1405BA100`.

## Met on the way

- A disassembler that rounds hides constants: `0x14259BDC4` is 1.1920929e-7, not 1e-7, and no real call of a match showed the difference. Compare every
  constant with its bytes, and let random inputs come close to every threshold.
- `pes_match_check` compares an answer in `xmm0` only for functions named with `PES_REPLACE_ANSWERS_A_FLOAT`.
- Two frames of the same program differ in their own milliseconds. Leave `debug.frame_ms` and `debug.commit` out when comparing.
- The state just before the kick-off has no moving men yet: look whether the functions were called before calling a stretch equal.
