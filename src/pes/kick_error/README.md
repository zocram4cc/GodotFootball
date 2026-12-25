# How far a kick strays

For a kick that is about to leave the foot or the head: how far can its direction, its height and its speed go wrong, to which side rather, and does it
fail altogether? The answer is a frame for the dice; `kick_launch` throws them.

## The size of the error (`quality.cpp`)

At the very worst a ball goes 22.5 degrees astray, sideways and in height, and is 30 % too hard or too soft. Four qualities from 0 to 1 bring that down.
PES sorts them and lets the bad ones pull: one bad quality is enough for a bad kick.

| quality | what lowers it |
|---|---|
| Contact | a longer swing a little; heel (0.7), overhead (0.8), sliding, rabona; a ball beside or behind him or at full stretch; **running across the way of the ball**, for an unskilled man up to 70 %; playing it backwards; a ball that still rolls fast, unless he has First-time Shot or One-touch Pass or it bounces up to him |
| What he tries | shots: a full gauge (35 %) and a rising ball (4 %); a controlled shot loses less (25 %). Passes: a speed over 60 to 85 km/h, 10 more for a skilled man, who also loses hardly anything |
| First time | the faster the ball and he meet, and the more it comes from beside him |
| Free | the opponents (`kick_pressure`) and a duel with the nearest, where Physical Contact counts, his against the opponent's |

His own skill (`kick_skill`) makes all of these milder and the bell curve narrower. **A shot's direction is not drawn by finishing alone: most of it is how he
stands, runs and is hampered.** Weak Foot Accuracy is not read at all; Weak Foot Usage works through the skill.

## To which side (`sides.cpp`, `by_clip.cpp`)

A pass is dragged along by a ball that comes from the side. A shot of a low ball goes too high 75 times in 100. A kick near the hardest he can gets too
soft, one much softer than the ball that comes gets too hard. Some clips have their own rule: headers while falling always go too high, heels backwards never.
Where a user aims by hand (INF), the direction does not stray at all.

## Miskicks (`error.cpp`, `placing.cpp`)

Three things can go wrong on top, the likeliest is taken: **the ball is too fast for him** (a long swing: from 22 to 38 km/h on, a short one from 39 to 51,
times how well he is placed for a ball that comes in this way and goes out that way); **he runs with his body turned away**; **he plays it behind himself**.
The first needs no luck: it spoils the kick by as much as its chance says. For a user who plays without help from the game none of the three exists.

For twisted headers PES adds his running speed where the least chance should stand, surely by mistake; that is kept, and marked.

## Proof

It replaces `0x14083CC30` with its parts `0x1408413C0`, `0x1408414A0` and `0x140840570`. Compared with PES's by `pes_match_check` on the calls of two stretches of a
match and on 21,000 random kicks (kinds, clips, balls, opponents, users): equal to the last bit, the dice drawn alike, every line run.

Evidence: [pes-re-kick-scatter](../../../docs/re/pes-re-kick-scatter.md), [pes-re-kick-kinds](../../../docs/re/pes-re-kick-kinds.md).
