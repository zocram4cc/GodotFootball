# The long ball's receiver, and breaking a kick off

## May this man get a long ball? (`0x1421240B0`)

Asked by the thought of a long ball (`carrier_long_ball`) for the man the plan names. "The target" is where the man will be in one second.

Never:

- a man PES's passes cannot get to, or a goalkeeper;
- **a switch from flank to flank**: a carrier more than 26 m from the middle line (half of the half length, as PES has it) does not hit a target on
  the other side that is wider than the goal area;
- a ball that has to travel more than 1.25 half widths (about 42 m) across the pitch.

The usual long ball (what `carrier_long_ball` asks) also needs:

- the target at least 20 m from the ball;
- the carrier facing within 90 degrees of it;
- the man at least 15 m farther up than the carrier now, and at least 40 m (squared distance 1600 in PES's ranking) from the goal the ranking is by;
- a mate of his within 20 m of him (somebody for the second ball), and at most one opponent within 3 m of him.

Two bytes change this. With the view's byte `+0x31C1` set (meaning OPEN) the facing, "farther up" and crowd tests are dropped, and a central target
(within two thirds of the half width) needs the man already beyond a line of the other team. A man on move 30 or 31 whom his team has called (word 7)
is not tested for mates and opponents around him, nor when the carrier's chosen plan is 6.

**The team's Attacking Area** (asked by a fourth argument): set to centre, the target must be within 17 m of the middle; set to wide, at least 17 m
out, and not wider out than the carrier himself.

Last, always: a lane from the ball towards the target (6 m long, 20 degrees, 1 m wide, 0.2 s ahead) has nobody of theirs in it.

**The other kind** (third argument; who asks for it is not traced here) replaces the usual tests: at least 15 m; the carrier not running faster than
10 km/h more than 100 degrees off the way of the attack; the first opponent (not their goalkeeper) at or beyond the target and within 15 m of it across
is not more than 3 m farther up than the target, and a pass within 30 degrees of the way of the attack goes at least 10 m across; at most 45 m along
the pitch. To find that opponent PES goes through their ranking, and tests for the goalkeeper with the place in the ranking, not the man's number.

## A reason to break a kick off (`0x142110840`)

Asked by `carrier_kick` (branch `Thinking`).

No, when: the team's level answers to 2 (INF what that is); he waits for room and has it; his choice is 11, 13, 22, 23 or 24; he is kicking with
0.15 s or less left before the foot meets the ball (or past it).

Otherwise yes, when any of:

- he is in a kicking move and: the place he aims at moved by more than 3 m, or his move is one PES stops (OPEN which), or the last event of kind 7 is
  not the one expected;
- his choice is 1 and a byte of his thinking is not set (OPEN);
- he still means a pass to a man's feet, and the man cannot be got to any more, or is not open at all (for choices 4, 6 and 10: openness of 1 is
  already too little), or the pass has become too hard (difficulty above 1).

`long_mate.hpp` and `break_off.hpp` are the rules, `numbers.hpp` their numbers, `pes_adapter.cpp` where PES asks and what it reads.

## Proof

UNPROVEN: not built, not compared.
