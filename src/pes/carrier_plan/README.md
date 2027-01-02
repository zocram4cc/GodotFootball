# The plan of the man on the ball

What he sets out to do: go past his man, look for the shot, cross, play it long and so on. PES's own rules, written by hand in place of translated
functions.

| file | holds |
|---|---|
| `numbers.hpp` | **every number, with its meaning.** The one place to change how players decide |
| `plan.hpp`, `plan.cpp` | the rules. No address of PES's in them |
| `pes_adapter.cpp` | where PES asks, and what the rules read of its match |

## How he chooses

He keeps a plan until it is over. Then the plans are asked in this order, and the first that may start is his:
one touch at the goal, behind the line, middle shot, curled shot, breakthrough, through pass, cross, long ball, change of sides. With none he plays on.

Five of them also need luck: the plan has a chance in percent, and a draw from 0 to 99 must not be above it. The same moment and plan always give the
same draw, so a match can be repeated. An ability counts from 70 on and gives its full share at 99 (at 90 for the breakthrough).

| plan | when | chance |
|---|---|---|
| Breakthrough | the attack is near the box, he faces the goal | 40 as a good dribbler (see below). Else 70 as one of the best or with Double Touch, but **20 with Speeding Bullet, Incisive Run or Mazing Run: it replaces the 70.** Dribbling, speed and physical contact up to 15 each; 70 at most |
| Middle shot | in shooting range, before the attack is near the box, the shot is free | 70 as Long Ranger or with one of four shooting skills; 40 more at stage 2 of the attack; kicking power and finishing up to 15 each; 5 to 80 |
| Curled shot | near the box, on the side that suits his foot | 30 for Incisive Run, 30 for the Long-range Curler skill; the same two abilities up to 10 each; 5 to 70. Without either he never does it |
| Cross | the ball is in a crossing zone | 70 or 50 as one of the best or a good long passer; else 50 as Cross Specialist, with Early Cross or Pinpoint Crossing, or if the team builds up with long passes; kicking power and finishing (not a crossing ability) up to 20 each; 40 to 80. Who is no crosser waits 5 to 10 seconds unless he is out wide |
| Long ball | not up front yet, no opponent right on him, and he has a mate for it | if the team builds up with long passes: 80 when he is free, 60 or 30 with an opponent near; 50 each for Long Ball Expert, Weighted Pass, Low Lofted Pass; 20 as a good long passer, 40 as one of the best. If it builds up with short ones: 10 each for the two skills. Lofted pass up to 10. No upper limit |
| Through pass | he has a mate for it, 3 m or more in front of the box, not in range | no draw |
| Change of sides | he has a mate for it, 5 m or more in front of the box; with the ball out wide the mate must stand on the other side | no draw |
| One touch at the goal | a mate's pass comes to him in front of the goal, at 15 km/h or more | no draw |
| Behind the line | he has a mate for it | no draw |

So the most a chance can gain from abilities is 45 points, and one playing style often weighs more than three abilities at 90.

**Good and best.** When it loads the match PES gives each man a grade for dribbling and one for long passes:

| grade | made of | good from | best from |
|---|---|---|---|
| Dribbling | the mean of dribbling, speed and acceleration, 2 less if dribbling or speed is under 82; 1 for each of Scissors, Flip Flap, Marseille Turn, Sole Control, Double Touch, Cross Over Turn, 3 at most | 83 | 88 |
| Long passes | lofted pass; 2 for Weighted Pass, 2 for Pinpoint Crossing, 1 for Low Lofted Pass | 83 (82 for goalkeepers, centre backs and forwards) | 88 |

**The team's setting Build Up** counts in the long ball and the cross: with Long Pass everybody counts as a crosser, and crosses without waiting.

## Asked of other modules

Which mate a plan is for and the crossing zones ([asked_more](../asked_more/README.md), [small_records_longmate](../small_records_longmate/README.md)), how near the opponents are, and what he then does with
the plan (which passes he looks at, where he runs).

## Proof

`pes_match_check` ([developing](../../../docs/developing.md)) with a development harness (not in the repository) that puts random situations into a
running match's memory: 0 of 133,067 to 161,416 calls differ for each of the 14 questions (may it start, is it over), 0 of 35,088 for the choice, and
each plan but "behind the line" was chosen in it at least 256 times. Every line here ran. Four stretches of play, 9,000 frames with two goals, are the
same with PES's functions and with ours, byte for byte.
What PES's function changes was compared over the whole memory of the match too (every 2nd to 997th call, 0.2 to 2.4 GB): the same bytes as with ours, and
nothing outside his plans.

Evidence: [pes-re-carrier-ai](../../../docs/re/pes-re-carrier-ai.md), section 4.4; [pes-re-com-styles](../../../docs/re/pes-re-com-styles.md).
