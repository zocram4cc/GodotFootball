# Player skills of ours

PES 2021 has 41 player skills, one bit each in a player's row. Beside them it treats a few single players specially, by their number in the code. Here that
becomes a skill anybody can have, in the same word, on bits PES leaves unused (41 to 63).

| skill | from | what it does |
|---|---|---|
| All Out | Usain Bolt | without a task at the ball he may run at his top pace; PES holds everybody else to 93 % of it, and to less when he is tired |
| Sweeper Keeper | Manuel Neuer | a goalkeeper stands up to 42 m out where others end at 15 to 20; comes for a ball if he is there first at all, without the lead others want; and with 3 s to spare he keeps the ball in play where others clear it up to 3.9 s |
| Feint Artist | Neymar | two feints become others that PES gives only to him, or to who has its skills 1, 2 and 3 at once |
| Lurker | Filippo Inzaghi | he may always start his run, waits by the box, and is not called to other tasks while he is one of two forwards |
| Storming Full Back | Roberto Carlos | he may overtake the man with the ball where others stay behind |
| Thunder Free Kick | Roberto Carlos | his free kick at goal starts from 110 km/h instead of 93, up to 140 instead of 100 to 120; with the outside of the foot it swerves fully |

Not in the skill Feint Artist: the kind 0x9 PES gives Neymar and Marcelo in a third place (`0x1407DDD10`), and Neymar's eight motions from the list of
special moves. Both hang on lists of single players PES asks in the same functions.

PES's own man keeps what he has: each rule asks "his number, or the skill". With no list given nothing is changed at all.

**Measured** in eight pairs of whole matches (757 against 721, five-minute halves): each man plays one match of a pair with the skill and one without.
The margins are 95 %.

- All Out: top speed off the ball +0.55 km/h (margin 0.14, from 26.8). Distance covered and time above 20 km/h: no change we could tell from chance.
- Sweeper Keeper: on average 2.8 m farther from his goal line (margin 0.4, from 8.6); for 95 % of the time within 21 m instead of 16.
- Thunder Free Kick: a free kick at goal leaves at 124 km/h instead of 106 (one real kick); more swerve with the outside of the foot.
- Feint Artist: **no effect in a match between computers**: they never ask for the two feints it changes.
- Lurker and Storming Full Back: PES's rules answer differently, but **no difference in play could be shown** (13 and 11 pairs of matches).

The figures: [pes-port-PlayerSkills](../../../docs/ports/pes-port-PlayerSkills.md).

Nobody has a skill: a whole match equals PES's own functions byte for byte.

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

What a skill does stands where the rule is, if the rule is by hand: All Out in [running](../running/README.md), coming out for a ball in
[keeper_rush](../keeper_rush/README.md). The other rules are still PES's own functions. While one of them runs, everybody with the skill carries the number of
the player PES made it for (`ByTheRuleFor` in `pes_adapter.cpp`). Neuer's special motion (`0x14074D000`) is not part of the skill.

A new skill: a bit in `Skill`, a name in `skills.cpp`, and the question `Has(...)` beside the player's number in the rule.

That PES leaves the bits alone, and how it was proven: [pes-re-special-players](../../../docs/re/pes-re-special-players.md).
