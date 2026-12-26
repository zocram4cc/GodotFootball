# Making a match reach a rare case

Needs `PES21_ROOT` (and, for `callers.py` and `disassemble.sh`, the image `PES_EXE`); `GF_SCRATCH` (a folder of yours: `layout`, the program `soak.py` builds in its output folder, `states/`, `prog/`); `GF_START_STATE`.

- `test_foul.patch`: a switch for the foul's judge. Apply it, build `pes_match`, take it out again: it never belongs in the source.
  `GF_TEST_FOUL="LEVEL:FOULER:VICTIM ..."`: level 1 foul, 3 yellow, 4 red, 9 a foul that hurts the victim; men 0 to 21, -1 as it is. `GF_TEST_INJURY`: the address
  of `match::Injury` in this state, rcx of `0x140481D70` (`trace_calls.sh`).
- `case.py PROGRAM STATE ORDERS SECONDS ERRORS`: plays a saved match to its end; a line at each change of keeper, men on the pitch, changes left, plan, period, stoppage.
- `flow.py`: the steps of the stoppages. `save_state.py`: a state out of a soak's run. `bench.py`: the men who can keep goal. `callers.py`, `disassemble.sh`: PES's code.
