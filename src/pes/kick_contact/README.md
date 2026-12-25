# The foot meets the ball

What does a foot (or a head, or any body) do to the ball? PES has no table for it but a small piece of mechanics, and this is it.

| question | answer |
|---|---|
| `Strike` | **The ball leaves along the line from where it is hit through its middle.** What the foot does along that line is the ball's speed; what it does across it only turns the ball. So a ball hit beside its middle goes to the other side, slower and spinning |
| `Rebound` | a ball against a foot, or a man who does not kick: 80 % of its speed along him and 40 % of that into him are left, and a fifth of its spin |
| `MostOffCentre` | how far beside the middle he can hit it, in radii: 8 to 26 % to the side, 5 to 21 % in height. More when he runs, with a long swing, for a ball that is to go across him or behind him, for one that comes fast (up to 1.8 times) and for one above the ground (up to 1.4 times) |

`Strike` first asks how the foot must go for the kick he means: along the kick, and across the ball fast enough for the spin. Then his foot goes wrong (`Stray`):
turned, lifted, too fast or too slow, and off the ball's middle. More than 8 turns a second no kick gives; PES then takes the speed down with the spin.

`numbers.hpp` holds every number; `pes_adapter.cpp` knows PES's memory.

## The way of a kick through PES

```
0x140717C50 the touch, once a kick
  0x1408397A0 the ball he leaves                      src/pes/kick_launch, on the branch CleanKick-wip
    0x14083CC30 how far the kick strays               kick_error
      0x14071D770 how well he strikes the ball        kick_skill
      0x140723320 what hampers him                    kick_pressure
      0x14071ECF0 how hard he can hit it              kick_speed
    0x140840130, 0x140875170, 0x140720AE0             kick_contact (here)
    0x140876360 the ball's flight                     ball_flight
  0x14083C590 a curled kick turns from its line       still translated
```

Free kicks and the like go through `0x140731D80` and `0x1407324B0` instead, still translated.

## Proof

It replaces `0x140875170`, `0x140720AE0` (with its parts `0x1407212A0` and `0x140720BD0`) and `0x140840130`. Compared with PES's by `pes_match_check` on 60,000 random
situations each (directions along the axes and straight back among them) and, for the first, on the calls of a stretch of a match: equal to the last bit, every
line run.
Without it and with it, 3,699 frames of two stretches with goals are the same, byte for byte (together with kick_skill, kick_speed, kick_pressure and
kick_error). A whole match was not compared yet.

## Next

1. `kick_launch` on the branch `CleanKick-wip`: what becomes of the kick, written, but not proven. `pes_match_check` on random kicks: the ball is right to the last
   bit but for one kick in about a thousand (seen: 1 of 1,041, its last bit), and where he loses his balance over the kick ours and PES's do not always agree
   (`ActionMayStagger` in `pes_adapter.cpp` always said no; and PES's change of clip writes to the object at the kicker's +0x3AE8, which the check must be told).
   `launch.inc` beside it is the random part of the check.
2. The curl `0x14083C590`, then the orders for shots `0x14080FA80`, lofted `0x140814640` and ground passes `0x140819200`, clearances `0x14081B950`, their elevation
   `0x14071E050` and spin `0x140721800`, set pieces `0x1407324B0`, and last the choice of the technique `0x1408364D0`.
