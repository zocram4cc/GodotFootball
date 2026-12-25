# Offside

PES's own rules for who is offside and when it is punished, written by hand in place of translated functions.

| file | holds |
|---|---|
| `line.hpp`, `line.cpp` | the offside line, and how far a man is beyond it. No address of PES's in them |
| `offside.hpp`, `offside.cpp` | the measures for whether a marked man takes part. No address of PES's in them |
| `pes_adapter.cpp` | where PES asks, the order of its questions, and what they read of its match |

| PES's function | when |
|---|---|
| `0x14045CF30` | every tick: the two lines |
| `0x1404621D0` | at every touch of the ball: marks the mates beyond the line |
| `0x14050DF20` | every tick, by the judge: an offside to punish, or one that waits is dropped |

**The line** is the last defender but one, the keeper counted like any other; or the ball, if it is nearer the goal; never past the middle. A man is
measured from head to toe, arms included.

**The marks.** When the ball is played, every mate on the pitch is measured by his foremost part. He is offside when its surface is more than 15 cm
beyond the line, 30 cm for an arm. PES keeps by how far: over 4 m, over 1 m, under 1 m, and also who is level within 1 m, which is onside. Nobody is
offside from a kick-off, a throw-in, a goal kick or a corner. A touch by a man who is marked himself changes no mark: that is for the judge.
A pass, shot or touch on purpose also wipes the other side's marks; a deflection does not.

**The judge.** While no foul is pending it asks whether a marked man takes part by now. He does if

1. he played the ball himself; or, while nobody else has the ball,
2. the other goalkeeper is making a save and he stands within 3 m of him, less than 15 degrees off the keeper's line to the ball; or
3. half a second after the last touch he goes for the ball: he is his side's first man to it, no mate who is onside is about as near, he runs where
   he is sent, and he beats the other side's first man. A high ball takes a lead of 25 frames; a low one 4 m, or to be within 5 m of it.

The whistle comes half a second later, with the frame and the place of the line from when the ball was played. The offside is dropped if the other
side's keeper has the ball safely before that (INF: from the flags it reads).

Proof: `pes_match_check` ([developing](../../../docs/developing.md)) with a development harness (not in the repository) that puts random situations
into a running match's memory: 0 of 11,501 lines, 0 of 9,643 touches and 0 of 22,440 judgements differ, among them 5,415 offsides and 263 that were
dropped. Every line here ran. Four stretches of play, 9,000 frames, are the same with PES's judge and with ours, byte for byte. Not covered: the
practice mode's own switch.
Evidence: [pes-re-duels-fouls](../../../docs/re/pes-re-duels-fouls.md), section 5; [pes-re-offside](../../../docs/re/pes-re-offside.md).
