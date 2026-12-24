# Offside

PES's own rules for when an offside is punished, written by hand in place of translated functions.

| file | holds |
|---|---|
| `offside.hpp`, `offside.cpp` | the measures. No address of PES's in them |
| `pes_adapter.cpp` | where PES asks, the order of its questions, and what they read of its match |

PES marks every man beyond the line at the moment the ball is played, by how far (over 4 m, over 1 m, under 1 m). That part is still translated
(`0x140A7B7A0`). While no foul is pending its referee asks every tick (`0x1405B6490`) whether a marked man takes part by now. He does if

1. he played the ball himself; or, while nobody else has the ball,
2. the other goalkeeper is making a save and he stands within 3 m of him, less than 15 degrees off the keeper's line to the ball; or
3. half a second after the last touch he goes for the ball: he is his side's first man to it, no mate who is onside is about as near, he runs where
   he is sent, and he beats the other side's first man. A high ball takes a lead of 25 frames; a low one 4 m, or to be within 5 m of it.

What follows (`0x1405B6660`: a pending foul, the whistle half a second later) is still translated code.

Proof: `pes_match_check` runs PES's function and ours one after the other and compares the man named
([developing](../../../docs/developing.md)): 0 of 6,636 calls differ in three stretches of play. Play alone never reached a save or a race for a high
ball. So a development harness (not in the repository) also put random situations into a running match's memory: 0 of 8,000 differ, 2,447 of them
offsides, and every line here ran. Not covered: the practice mode's own switch.
Evidence: [pes-re-duels-fouls](../../../docs/re/pes-re-duels-fouls.md), section 5; [pes-re-offside](../../../docs/re/pes-re-offside.md).
