# The thought of a safe pass

When the man on the ball wants to be rid of it (PES's function `0x14212B520`). He thinks of it when his plan asks for it
([carrier_list](../carrier_list/README.md)); which of his thoughts he then acts on is [carrier_choice](../carrier_choice/README.md)'s.

| file | holds |
|---|---|
| `safe_pass.hpp` | when he thinks of a safe pass, with its numbers. No address of PES's in it |
| `feet.hpp`, `feet.cpp` | the questions asked of each mate for a pass to the feet |
| `numbers.hpp` | every number of those questions and its meaning |
| `pes_adapter.cpp` | where PES asks, what the rules read of its match, and the answer written back |

1. **Is he pressed?** Always when he is in danger. Else: an opponent in his first ring, or more than one in the second, or one in the third while
   he faces more than 135 degrees from where he is going.
2. Not in danger: if the way from him to the goal is free (an 80 degree cone, 3 m wide, as far as the goal), there is nothing to be safe from.
3. Pressed, he sends the ball **into space** to a mate, if there is one (`0x142128490`, `space.cpp`: the nearest mate within 30 m who
   runs with the attack, can be sent a clear pass on into space and has 10 m of free way beyond it). **UNPROVEN: not built, not compared.**
4. Else he passes **to the feet** of a mate (`0x142126B70`, below), as a one-two when the mate can run on and give it back
   ([carrier_one_two](../carrier_one_two/README.md)).

## Whom a safe pass goes to at his feet

Each mate he can reach (PES's pass to his feet says so) is asked these in turn; one no and he is out. Openness is PES's 0 (an opponent is in the way)
to 5 (wide open).

1. **The goalkeeper** only when the man is in danger or has an opponent in his first ring. Without the ball at his foot, besides: not a ball over
   60 km/h (or one 0x140A6D0D0 objects to, INF) for a keeper within 15 m; not a keeper over 40 m away when the man is 5 m past his side's line; not a
   ball 1.5 m up; and only when he is hemmed in.
2. Without the ball at his foot, no mate within 15 m of their own goal.
3. **May he turn so far?** The slower he is and the nearer the mate the more: 60°, up to 30° more for a slow man, up to 30° more for a near mate, 20° for
   openness 4 and 30° for 5; 120° in danger; 45° to the keeper; always 45° to 135°. A backwards pass is also out when his body goes against the attack.
4. **How far:** 5 m (keeper 10 m) to 40 m. A backwards pass 15 m when he has his back to it or the ball is in their half, 60 m to a wide open keeper;
   with the team's mode at 3 or more, 15 m.
5. No pass PES rates as too hard, and no mate nearer than 5 m who runs over 20 km/h.
6. **Is the opponent far enough** from where the mate will be, and **has the mate more room than he has?** Not asked of a hemmed in man passing far
   towards the attack.
7. Is the mate freer than the man (for a pass that turns 80° or more), is he open enough (3; the keeper 4; a hemmed in man passing ahead 2), is the way
   free, and for the keeper is no opponent before him.

Of two who pass: near his own goal the more open one; of two equally open the later one when the earlier has more metres to the nearest of the man's own
side (PES measures to his own side here, not to the opponents), else, when those two distances differ by less than 5 m, the one farther up the pitch.
Elsewhere the one farther up the pitch. A dribbler turned from the attack with an opponent on the ball takes the mate he has to turn less to.

## Proof

`pes_match_check`, 0 differ in four matches (711v701 seed 5 and 701v702 seed 3 at level 5, 711v701 seed 5 at levels 0 and 2; 13,392 calls, with
made-up situations), every line run. Two whole matches (45,727 and 38,821 frames) with the ten thoughts written so far are the translated ones in
every byte of every frame but the clock of the frame (31-12-26).

**0x142126B70 by hand** (01-01-27, stock values), UNPROVEN in full: 0 differ in two matches (`--level 5` 869 calls, `--level 0` 561); the third to
fifth match, the made-up situations, the line counts and the whole matches are still to be run (the harness is in the scratch directory).

## Open

What rules a safe pass out (a byte of his view, +0x31C0).
