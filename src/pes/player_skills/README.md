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
| Joga Bonito | Ronaldinho | four feints and their further steps, his way of falling and of taking the ball down, three trap motions, his kick, free kick and penalty motions |
| Step Master | Cristiano Ronaldo | two feints of his own, a trap on the back, his two instep kicks |
| Cut-in Touch | Romario (and Robben's list) | a double-touch cut |
| Curl Master | David Beckham | his curled long kick and free kick run-up |
| Show Fall | Neymar | his own way of falling |
| Sole Trap | Marcelo | takes a high ball under the sole |
| Roulette Touch | Iniesta | a roulette on the first touch |
| Chapeau Touch | Insigne | two flick-over motions |
| Sombrero Touch | Diego Souza | counts as having PES's Sombrero in one choice of a trap |
| Turning Lean | Figo | leans by angles of his own while he turns |
| Raw Strike | player 2344 | the kick's aim is not corrected unless he touched the ball last (inferred) |
| Box Crosser | player 2560 | a motion flag of his own for a ball into the box (inferred) |
| Eighth Move | player 43297 | a motion flag of his own; what it changes is unknown |
| Switch Turn | player 9612 | two turns of his own |
| Nedved Drive | Nedved | his curled long kick |
| Outside Touch | player 3582 | his short pass with the outside of the foot |
| Robben Drive | player 3997 | his instep long kick |

Computer players hardly ever use Feint Artist, Show Fall and Robben Drive, never Chapeau Touch and Sombrero Touch (inferred), and of Joga Bonito and Step Master hardly any
feints; the descriptions on the player page say so. When each comes up: [pes-re-card-triggers](../../../docs/re/pes-re-card-triggers.md).
The others came up (All Out was measured, not counted). Only All Out, Sweeper Keeper and Thunder Free Kick have a measured effect on play.

PES's own man keeps what he has: where PES asks a man's number for one of these rules, one who has the card answers with the number the rule was made
for. With no list given nothing is changed at all.

**Measured** in eight pairs of whole matches (757 against 721, five-minute halves): each man plays one match of a pair with the skill and one without.
The margins are 95 %. These are from before the cards were moved to one hook and Lurker grew from 6 places to 22; not measured again since.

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
| `give.hpp`, `pes_adapter.cpp` | adds the bits when PES makes a man's row of the squad (`0x141FE9B00`); PES itself carries them on to the pitch and to who comes on; the rules |

So they count from the next match PES loads. A match that already stands, from a saved state, keeps the men it has.

What a skill does stands where the rule is, if the rule is by hand: All Out in [running](../running/README.md), coming out for a ball in
[keeper_rush](../keeper_rush/README.md). The other rules are still PES's own functions. `pes_adapter.cpp` answers them in the two functions that tell a
man's number (`0x140A62D90`, `0x140A641D0`), by the place that asks, and in the two that read PES's lists of single players.

There is no bit left for a further skill. Beside the skills' names a line may hold two things that have no bit:
`Star` (the crowd greets him as it does PES's stars, before a penalty shoot-out; only read) and `Celebration of NUMBER` (the goal celebration of one of the
35 players PES has one for; another number is reported). Example: `115: Star, Celebration of 7511`.

That PES leaves the bits alone, and how it was proven: [pes-re-special-players](../../../docs/re/pes-re-special-players.md).
