# How players decide on the ball

What PES 2021's own players do with the ball, as read in its code and proven against it. No guesses unless marked "not certain". Every number stands in
the `numbers.hpp` of the module named in the heading; change it there and the players change.

**Plan, list, choice.** He sets himself a plan. The plan puts what he could do in an order. He does the first thing on that list that no rule forbids.
**There are no points,** nothing is weighed against anything else.

## 1. The plan ([carrier_plan](../../src/pes/carrier_plan/README.md))

Asked in this order, the first that fits is his: one touch at the goal, behind the line, middle shot, curled shot, breakthrough, through pass, cross, long
ball, change of sides. With none he plays on. Five of them also need luck:

| plan | chance in 100 |
|---|---|
| Middle shot | 70 as Long Ranger or with one of four shooting skills, 40 more in the second stage of the attack; kicking power and finishing 15 each; 5 to 80 |
| Curled shot | 30 for Incisive Run, 30 for Long-range Curler, abilities 10 each; at most 70 |
| Breakthrough | 40 a good dribbler, 70 one of the best or with Double Touch; **only 20 with Speeding Bullet, Incisive Run or Mazing Run**; at most 70 |
| Cross | 50 a crosser or good long passer, 70 one of the best; 40 to 80. Without a crosser's skills he waits 5 to 10 s |
| Long ball | if the team builds up long: 80 when he is free, 30 with an opponent near, 50 more per matching skill. If it builds up short: 10 per skill |

"Good" is 83, "one of the best" 88, from the ability and the skills that belong to it. An ability counts from 70 on.

## 2. The list ([carrier_list](../../src/pes/carrier_list/README.md))

**Shot first, then clearance,** then the passes, in an order the plan gives. Without a plan: in front of goal, into space, one-two, forward.
A poor team thinks slowly: a pass waits 1 s at team level 0, 0.17 s at 4, nothing at 5 and 6. A shot never waits.

## 3. The choice ([carrier_choice](../../src/pes/carrier_choice/README.md))

- A shot from farther than about 18 m gives way to a pass into space.
- He does not clear the ball if a good pass is on, unless an opponent is near and no mate really open.
- No pass straight back within 2 s. No pass back once he is through on goal.
- With Pinpoint Crossing he takes a cross before another pass.
- At a low team level only men with One-touch Pass or First-time Shot play a ball the first time.

## 4. The shot ([carrier_shot](../../src/pes/carrier_shot/README.md))

**No luck in whether he shoots:** the same situation always gives the same answer.

| from | he shoots |
|---|---|
| 11 m, or 12 m with a ball for the head | always |
| 20 m and 40 degrees | always, if the goalkeeper is on the ground or busy (diving, catching, punching) |
| close, 18 m | if half the way is free. Farther than 11 m and free himself he goes nearer first |
| 24 m | if two thirds are free; before the box only with Knuckle, Dropping or Rising Shot or as Long Ranger |
| the side | finishing against distance, angle and turn: 80 helps nothing, 105 makes up for everything |

Kinds: knuckle shot 10 in 100 with the skill, volley 65 in 100. He aims inside the better post; below team level 6 up to 1.2 m off.

## 5. The passes ([carrier_passes](../../src/pes/carrier_passes/README.md), [carrier_forward](../../src/pes/carrier_forward/README.md))

- **Every mate gets a mark from 0 to 5: how open he is.** The opponent nearest to the line of the pass decides. An opponent in a 5 m band along it: 0.
- An opponent far along the way guards more of it than one near the ball; passes first time, turned or under pressure are cut off more easily.
- A low pass of 80 or less gives no help; 99 takes 30 percent off that difficulty.
- **Forward goes to the open mate farthest up the pitch,** 6 to 45 m away. He must have mark 2 to 4 and 1.5 m of room; 8 m near the own goal.
- A Classic No. 10 who is open gets it before everybody else.
- If no one is open: into the space ahead of a mate, 5 to 20 m, if he is there 2 m before any opponent.

**Into the space in front of the goal** ([carrier_space](../../src/pes/carrier_space/README.md)) is a thought of its own:

- He goes himself if 20 m in front of him are free and no opponent is within 6 m of the ball.
- The place must be within 15 m of the goal or behind the line of the defence, and not beyond the penalty spot.
- The mate needs a free way to the goal, or he runs at it with more than 14 km/h.
- **Attacking Area decides between two:** the wider man for the wings, the more central one for the middle.

**To a mate in front of the goal** ([carrier_in_front](../../src/pes/carrier_in_front/README.md)):

- He keeps the ball if he has the goal straight in front of him, or 20 m of free way to it.
- The mate must be less than 15 m straight in front of the goal in half a second, with nobody right on him. The one with the most room gets it.

**The one-two** ([carrier_one_two](../../src/pes/carrier_one_two/README.md)):

- Only with an opponent to go past, less than 10 m before the line of the defence.
- **The team level decides how many:** none at 0 to 3, one at 4, two at 5 and 6. A higher attack level or an attack further up allows one more, from level 2 on.
- The mate must be near (3 to 20 m), open, and beside the attack, not straight ahead.

## Odd, and kept

- A playing style for runs makes a man go past his opponent less often: one of the best dribblers starts at 70, with Mazing Run at 20.
- The high forward ball and a few checks compare metres with square metres, so they hardly ever come true.
- Of two mates to play into space PES means to take the more central one, but takes the later in the team list.

## Not read yet

How he starts the one-two as a thought of its own, the safe and the long pass, the cross, the clearance and the dribble; and how well he hits the ball.
