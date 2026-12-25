# The decision to shoot

Does the man on the ball shoot now, where does he aim, and which shot is it. PES's own rules, written by hand in place of the translated function and
its seven parts.

| file | holds |
|---|---|
| `numbers.hpp` | **every number, with its meaning.** The one place to change when players shoot |
| `shot.hpp`, `shot.cpp` | the sums. No address of PES's in them |
| `pes_adapter.cpp` | where PES asks, the questions in their order, and what they read of PES's match |

## When he shoots

The questions come in this order. **Nowhere is there a draw whether he shoots:** the same situation always gives the same answer.

| question | answer |
|---|---|
| Must he not? | no shot if the ball comes badly to him (from behind, or still more than 20 m from the goal), or if his plan still has a target he can reach, unless he is within 16 m |
| Does he shoot whatever is in the way? | yes within 11 m; with a ball for the head within 12 m; within 20 m and 40 degrees **if the goalkeeper is on the ground or busy** (diving, catching, punching, kicking); at the end of the plan "one touch at the goal" |
| Is he looking for the middle shot? | that plan ([carrier_plan](../carrier_plan/README.md)) shoots as soon as he sees part of the goal and is turned to it; a weak foot of 3 or more doubles how far he may be turned |
| In front, **close** (18 m, more for a good finisher) | if he is turned to the goal and half the way to where he aims is free. Free and farther out than 11 m he goes nearer first, when the way is open |
| In front, **in range** (24 m) | two thirds of the way free. **Before the box only with Knuckle Shot, Dropping Shot, Rising Shot or as Long Ranger** |
| In front, farther | a third of the way free, and the goalkeeper more than 25 m from where he aims |
| From the side | in range the distance and the angle count half each, his turn a fifth; that must not be more than his finishing makes good: nothing at 80, all at 105. Dropping Shot or Rising Shot count as 15 finishing. Close or farther out it goes by a free way (a third) and the goalkeeper's place |

So for most situations finishing does not decide *whether* he shoots; it moves the edge of the close range, and it decides from the side.

## Which shot

| shot | when |
|---|---|
| Curled, high inside a post | instead of any other, with the skill Long-range Curler or the plan for a middle or curled shot, if his strong foot suits the side (or his weak foot is of grade 3). Teams of a low level never |
| Chip | instead of any other from 10 m on, if the goalkeeper is far enough off his line and no opponent guards it. Teams of a low level never |
| Knuckle shot | with the skill, turned to the goal, 10 times in 100 |
| Volley | the ball above 0.7 m within 8 m, 65 times in 100 |
| Plain | all others |

## Where he aims

He compares two places, one inside each post, and takes the better: the one with a free way, farther from the goalkeeper, and that he is turned to.
**Below team level 6 both places are moved to the same side, more the lower the level, a third of half the goal (1.2 m) at the lowest.** How well he then hits it is not decided here.

PES compares some plain distances with squared ones, surely by mistake; that is kept, and marked in `numbers.hpp`.

## Proof

`pes_match_check` ([developing](../../../docs/developing.md)) with a development harness (not in the repository) that puts random situations into a
running match's memory: 0 of 155,918 calls differ, about a third of them shots of all five kinds, and every line here ran. Four stretches of play, 9,000
frames with two goals, are the same with PES's function and with ours, byte for byte.
On 199 of them the whole memory of the match was compared too (0.2 to 2 GB): the same bytes change, but for a cell PES's sort takes from the heap and
gives back.

Evidence: [pes-re-carrier-ai](../../../docs/re/pes-re-carrier-ai.md), section 4.
