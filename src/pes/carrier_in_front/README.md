# The pass to a mate in front of the goal

When the man on the ball gives it to a mate who can finish, and to whom. PES's own rules, written by hand in place of two translated functions. `numbers.hpp`
holds **every number, with its meaning**; `pes_adapter.cpp` where PES asks, and what the rules read of its match.

**He keeps the ball** when he stands straight in front of the goal himself, or has 20 m of free way to it.

**A mate will do** when all of this is right:

- half a second from now he stands straight in front of the goal, less than 15 m away, with no opponent right on him
- he is 5 to 30 m away and open: mark 3, or 2 within 15 m ([carrier_passes](../carrier_passes/README.md))
- the turn for the pass is less than 90 degrees; 140 when no opponent is within 5 m; 117 for a ball he plays the first time with Low Pass over 70 (One-touch Pass
  counts 20). Within 10 m any turn will do

**Of several** the one with the most room gets it, to his feet.

## Proof

`pes_match_check` ([developing](../../../docs/developing.md)) with a development harness (not in the repository) that puts random situations into a running
match's memory: 0 of 19,341 thoughts and 18,869 choices differ (2,251 mates found in 15,000 situations), and every line here ran. Four stretches of play,
9,000 frames with two goals, are the same with PES's functions and with ours, byte for byte. So are the first
33,677 frames of a whole match; there the run with PES's functions was cut off by its time limit. All 35,620 frames with ours equal those from before this
module was written.
