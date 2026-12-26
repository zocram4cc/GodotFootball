# Keeping clear of a mate

PES's rule for whom a man of the computer's keeps clear of on his way, and how much room he leaves. Written by hand in place of `0x1405BC1F0` and the
four functions only it calls (`0x1405BB1E0`, `0x1405BC7F0`, `0x1405BBD70`, `0x1405B94F0`).

| file | holds |
|---|---|
| `avoidance.hpp`, `avoidance.cpp` | the numbers, and how much room which mate is given |
| `pes_adapter.cpp` | who gives way to whom, as read from PES's match |

- **He has the right of way** himself if he is steered by a pad, has the ball or is to get it.
- **His side has the ball:** he keeps clear of the mates whose task is more urgent than his. Only the carrier counts right after a kick-off or a
  corner, right after the ball changed sides as long as fewer than two mates are ahead of it, while he waits, and when the man with the ball has
  him in mind. While the own goalkeeper holds the ball the distance is the owner's `distDefence`.
- **The other side has the ball:** he keeps clear of mates who go for it: the most of one who is about to play it (`dist`, `distInner`), less of one
  who runs to it (`distShort`), a metre of one who presses.
- A mate is looked at from 5 m outside his room. How the man then goes around him is still PES's own code, `0x1405B98C0`.

This differs in two points from the tuning page [docs/atlas/avoid.md](../../../docs/atlas/avoid.md). `dist`, `distInner` and `distShort` count while the side does **not** have the
ball, `distDefence` while its goalkeeper holds it. And the times after a kick-off, a corner and a change of the ball do not switch the rule off; they
leave only the carrier to keep clear of. Both follow from the branch on the side's byte `+0x255`, which is 1 for the side with the ball.

**It rarely matters.** In a stretch of 4,300 frames PES asked 2,490 times and the answer was always that the way is free. In 40 of them a mate stood in
the way and PES's own code changed his order all the same.

Proof: `pes_match_check` on every call of a stretch and on 49,800 random situations, which reach every line; a stretch of a match, frame by frame, with
and without this directory. Names marked `INF` are our reading.
