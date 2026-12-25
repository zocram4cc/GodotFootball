# The one-two

Two questions: can the man on the ball run on after his pass, and can the mate give it back? If both are yes, a pass to the feet becomes a one-two. PES's own
rules, written by hand in place of two translated functions. `numbers.hpp` holds **every number, with its meaning**; `pes_adapter.cpp` where PES asks, and what
the rules read of its match.

**He runs on** when

- an opponent stands before him, within 15 m of where he is going: the one to go past
- he is less than 10 m before the line of the defence, 40 m or more from his own goal, not close to the other one and not beyond the edge of the box
- the attack is at the front, or he plays in midfield or attack
- not too many of the team are on such a run already

| team level | runs at a time |
|---|---|
| 0, 1 | none, ever |
| 2, 3 | none |
| 4 | 1 |
| 5, 6 | 2 |

One more, but never over 2, with an attack level of +1 or +2, or while the attack is in the middle or arrives at the front.

**The mate gives it back** when he is open (mark 3), stands beside the attack and not straight ahead, does not have his back to the ball and is near: 3 to 20 m
for a pass forward without a turn, less with every degree. The passer turns no more than 120 degrees, 80 when he runs.

## Proof

`pes_match_check` ([developing](../../../docs/developing.md)) with a development harness (not in the repository) that puts random situations into a running
match's memory: 0 of 19,277 questions about the runner and 226,628 about a mate differ (318 and 6,924 of the first 15,000 situations said yes), and every line
here ran. Four stretches of play, 9,000 frames with two goals, are the same with PES's functions and with ours, byte for byte. So are the first
33,677 frames of a whole match; there the run with PES's functions was cut off by its time limit. All 35,620 frames with ours equal those from before this
module was written.

The name is PES's: the run is its action 37, `ONE_TWO_PASS_RUN`.
