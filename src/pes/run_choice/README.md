# Which men a run takes

PES's shared choice (`0x140602060`, with its comparison `0x140602040`), written by hand. The [run manager](../runs/README.md) calls it through the
table of each kind of run that uses it: chance, counter, second-line, line-break, diagonal, pull-away and post-play. What a kind of run is made of
stays in its own, still translated, functions: who may run (`+0x20`), where to (`+0x30`) and what it is worth (`+0x28`).

## The rules

- With as many already under way as the limit, nothing happens; chance runs are weighed all the same.
- Every man who may is given a place to go and a worth. With nobody worth anything, nothing happens.
- The men are taken from the best down (PES's `qsort`), while the worth is above 0. A chance run (other than its kind `0xD`), a counter run or a
  line break is not given to a man whose combination is under way (a one-two or a pass and go, `0x1405AC450`) unless his playing style asks
  (`0x140601D80`). Only one chance run of kind `0xE` starts at a time.
- Among men of exactly the same worth, one who is doing nothing and stands higher in the run's preference takes the place (PES compares from the
  second of the list on, and gives up at the first of another worth).
- It stops at the limit, at the kind's own most at once (`+0xE4`: 11 for chance runs, 1 for the others), or after the eleventh man of the list.
- Chance runs above the limit: men the mask has marked give up their run, in the order of the team's list `+0xC060`.

## Proof

- `pes_match_check`, 0 differ: 711-701 seed 5, 701-702 seed 3 and 702-732 seed 7 with `--freehand 1` and nonsense formations; 15547, 15547 and 13811
  choices, about 4 million comparisons a match.
- Every line and both ways of every condition ran in a comparison (gcov). A harness, not kept in the tree, put made-up answers of the runs (masks,
  worths with ties and not-a-numbers, kinds) into twelve more calls beside every real one, with made-up limits, states, preferences and
  combinations, and a side PES never has for the men past the 22nd: 186564, 186564 and 165732 calls, 0 differ.
- Whole matches in every byte of every frame, `pes_match` against the binary of `be51d8a55`: 711-701 seed 5 (35772 frames) and 701-702 seed 3
  (62397 frames). Only the frame's computing time (`+0x2115c`) and the commit in `MatchDebug` differ.

`even_so.hpp`, `even_so_adapter.cpp`: the playing-style question itself (`0x140601D80`). UNPROVEN: not built, not compared.
