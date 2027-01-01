# To whom the goalkeeper passes

`mate.hpp` holds the two choices, `numbers.hpp` every number, `pes_adapter.cpp` what is read from PES.

| PES | what |
|---|---|
| `0x142132660` | the mate of a short pass |
| `0x142132020` | the mate of a long pass |
| `0x142131F00` | a copy of what PES makes of one pass (248 bytes); only the short choice uses it |

**Short pass.** He goes through his team's list and takes the first mate who: can be reached, has his front to him if within
15 m, is not turned too far from the line of the pass, stands free enough, will be 5 to 40 m away in a third of a second and
has an open line to his feet. A mate with playing style 8 is taken at once, wherever he is in the list. PES then compares
every later mate with the first and keeps the first whatever comes out: "the best option" does not exist.

**Long pass.** Only mates 35 m or more away, within 80 degrees of the attack, with a clear lane. The first one is the choice;
a later one replaces him by being more than 5 m higher up, or, within 10 m, by having more than 5 points more of one
attribute. The team's named man (`+0x4B44`) is taken at once. No ball goes from one wing to the other. An urgent pass drops
the checks of where the mate stands. PES also asks for "more than 10 m higher" after "more than 5 m higher": never true.

Open: the name of playing style 8, of attribute 49, of tactic toggle 2 and of the team's named man.

## Proof

UNPROVEN: not built, not compared.
