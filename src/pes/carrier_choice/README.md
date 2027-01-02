# The choice of the man on the ball

Several times a second he has a list of things he could do now: a shot, passes of several kinds, a cross, a clearance. This picks one. PES's own rules,
written by hand in place of the translated function.

| file | holds |
|---|---|
| `numbers.hpp` | **every number, with its meaning.** The one place to change how players choose |
| `choice.hpp`, `choice.cpp` | the rules. No address of PES's in them |
| `pes_adapter.cpp` | where PES asks, the walk through his list, and what the rules read of PES's match |

## How he chooses

**There are no points.** His plan has put the list in an order ([carrier_plan](../carrier_plan/README.md)); he walks down it and does the first thing no
rule forbids. The rules:

| about | rule |
|---|---|
| A shot | from outside the close range (18 m, more for a good finisher) it gives way to a pass into space, if he has one |
| Clearing the ball | he passes instead if a pass into space, forward or long is on, or a safe one; unless he is in trouble: opponents near and no mate really open. A ball in the air, pressed, he clears |
| A pass back | not once he is through on goal, unless his way forward is gone |
| A return pass | not straight back to the man he has it from, for 2 seconds |
| A ball he does not have yet | a pass the first time needs the skill One-touch Pass, a shot First-time Shot (above his head: nothing). **Asked only of teams of a low level** |
| A cross | with the skill Pinpoint Crossing he prefers a cross to another pass, if both are on |
| A dribble | he passes safely instead if it turns back (130 degrees off his course) with two opponents near him |

In a running match the dribble was never in the list, so its rules are proven only with lists made up for the test.

## Asked of other modules

The passes and crosses the list is made of are each in their own module: [carrier_space](../carrier_space/README.md), [carrier_in_front](../carrier_in_front/README.md), [carrier_one_two_pass](../carrier_one_two_pass/README.md),
[carrier_safe_pass](../carrier_safe_pass/README.md), [carrier_long_ball](../carrier_long_ball/README.md), [carrier_cross](../carrier_cross/README.md), [carrier_early_cross](../carrier_early_cross/README.md) and [carrier_clear](../carrier_clear/README.md); what he sees of the mates is
[carrier_passes](../carrier_passes/README.md), the order of the list [carrier_list](../carrier_list/README.md), the shot [carrier_shot](../carrier_shot/README.md) and the pass forward [carrier_forward](../carrier_forward/README.md).

## Proof

`pes_match_check` ([developing](../../../docs/developing.md)) with a development harness (not in the repository) that puts random situations into a
running match's memory: 0 of 372,930 calls differ, and every line here ran. Four stretches of play, 9,000 frames with two goals, are the same with PES's
function and with ours, byte for byte.
On 169 of them the whole memory of the match was compared too (0.2 to 2.4 GB): neither changes any of it.

Evidence: [pes-re-carrier-ai](../../../docs/re/pes-re-carrier-ai.md), section 3.
