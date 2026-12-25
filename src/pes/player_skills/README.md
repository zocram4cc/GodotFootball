# Player skills of ours

PES 2021 has 41 player skills, one bit each in a player's row. Beside them it treats a few single players specially, by their number in the code. Here that
becomes a skill anybody can have, in the same word, on bits PES leaves unused (41 to 63).

| skill | from | what it does |
|---|---|---|
| All Out | Usain Bolt | without a task at the ball he may run at his top pace; PES holds everybody else to 93 % of it, and to less when he is tired |

PES's own man keeps what he has: each rule asks "his number, or the skill". With no list given nothing is changed at all.

## Who has which

A text file, given to the match program with `--skills FILE`. One player a line: his number in PES's database, a colon, his skills:

```
# number: skills
115894: All Out
```

Upper and lower case are the same, a `#` starts a comment. What is not understood is named on the terminal, with its line, and left out; the rest counts.
The file belongs beside the EDIT save, which is not touched: PES has no field for these, and reads its save as before.

## How it gets into the match

| file | holds |
|---|---|
| `skills.hpp`, `skills.cpp` | the skills, their names and the file |
| `give.hpp`, `pes_adapter.cpp` | adds the bits when PES makes a man's row of the squad (`0x141FE9B00`); PES itself carries them on to the pitch and to who comes on |

So they count from the next match PES loads. A match that already stands, from a saved state, keeps the men it has.

What a skill does stands where the rule is: All Out in [running](../running/README.md).

A new skill: a bit in `Skill`, a name in `skills.cpp`, and the question `Has(...)` beside the player's number in the rule.

That PES leaves the bits alone, and how it was proven: [pes-re-special-players](../../../docs/re/pes-re-special-players.md).
