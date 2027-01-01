# The thought of carrying the ball on

The man on the ball always keeps a carry ready: each time he decides, before anything else is old enough to act on, he thinks about taking the ball on
([carrier_think](../carrier_think/README.md)). Most of his actions with the ball are this one. PES's function `0x14212FE70`.

| file | holds |
|---|---|
| `numbers.hpp` | **every number, with its meaning**, and the moves |
| `dribble.hpp` | the rules. No address of PES's in it |
| `pes_adapter.cpp` | where PES asks, what the rules read of its match, and the answer written back |

## In order

1. His pauses count down (after a move on the spot he makes none for 4 thoughts).
2. The opponents are listed where they will be in 0.3 s, or at the moment his clip touches the ball (PES's `0x14212DC80`, translated).
3. **The answer of before stays** for 0.2 s, if it was one, his motion is not a move on the spot, and the clip's touch is near (0.1 s before or after).
4. Else: may the ball just run on (`0x142131810`, translated)? Else a way is chosen against the listed opponents (`0x14212EC20`, translated).
5. **Room.** Unless the goal is in front of him and close: a way that turns him more than 60 degrees is checked.
   - An opponent within 3 to 6 m (less the farther up the pitch): if he is on the side of the turn (or the turn is beyond 135 degrees) and at
     most 30 degrees outside it, the way is turned 100 degrees from where he faces, away from him.
   - No opponent that near, and a turn beyond 100 degrees: if he is out wide, outside the goal area, and faces more than 45 degrees away from the
     other side's penalty spot, the way is turned 100 degrees towards it.
   - A turned way is taken only when there is room that way (`0x140A4DDC0`).
6. **A move on the spot**, when he faces within 45 degrees of where he is going, the attack is in its third stage and nobody is in his second ring:
   with nobody in the third ring either, a man with the Scissors Feint or the Trickster style makes one of two feints, anybody else (and he, when
   somebody is there) the plain move.
7. Else he may **go past a man** (`0x142130EE0`, translated): he started already, or he faces within 60 degrees of his course, the attack is far enough,
   at most two men stand in the lane to the plan's place, and his plan or his grade allows it.
8. Else he **carries it on**: with a cross planned and near the box, a chop towards the plan's place when he is fast; else with a long ball or such a
   cross one way (move 4), else PES's `0x14212F1C0` (translated) picks one of three (4, 5 or 6).

## Odd, and kept as PES does it

- How much room he asks for shrinks up the pitch by "his number in the match times his x" over the box line: PES takes the man's number where his
  team's direction belongs. For most men it means the same thing with the signs of the two halves the other way round.

- The answer of `0x142130EE0` has a byte nobody sets, and takes what lies on the stack there: the saved copy of a number PES's function keeps in a
  register (60 or 5). We hold the same numbers in the same registers, so the byte comes out the same. Nothing is known to read it.

## Left out

PES's function also: asks for his team's data and does not use it; writes a number into the answer that it then overwrites; has a branch for men
with a dribbling grade that changes nothing (its two conditions on the same angle exclude each other); and has two ways of carrying that nothing can
reach: move 3 (asked for exactly when the chop before it was already taken) and a carry without a direction (`0x14212F1C0` answers only 4, 5 or 6).
None of this is here.

## Proof

`pes_match_check`, 0 differ in four matches (711v701 seed 5 and 701v702 seed 3 at level 5, 711v701 seed 5 at levels 0 and 2; 23,278 calls, with
made-up situations), every line run. Two whole matches (45,727 and 38,821 frames) with the ten thoughts written so far are the translated ones in
every byte of every frame but the clock of the frame (31-12-26).

## Open

What the ways of carrying (moves 4 to 6) look like; the flags at +0x29C and +0x2B8 of the thought, the ball event 6 that pauses it, and what
`0x140A6E1C0` says of a motion (here: a move on the spot, INF).
