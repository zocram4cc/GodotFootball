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

# Defending

There is no luck in any of this: the same situation always gives the same answer. As on the ball there are no points; the first thing that no rule forbids is done.

## 1. Who goes to the man on the ball ([defender_press](../../src/pes/defender_press/README.md))

**One man faces him.** The one who goes for the ball takes him if he is within 8 m (10 m if he had him before) and stands between him and the goal. Otherwise the
marking of all men finds somebody.

**A second man helps, from behind the carrier,** never while the ball is above 1.5 m:

| when | who | how far off at most |
|---|---|---|
| he is on the carrier's heels already | the nearest of midfield or attack | 3 m, 5 m if the carrier shoots |
| the carrier is where the Containment Area wants him, with one of ours at his side or back | the nearest of midfield or attack | 10 m |
| a forward pass has just come | the nearest who may leave his man | 6 m |
| Frontline Pressure in their half, or the ball in front of our box | from the line in front of the first man's | 6 m |
| Tight Marking on the carrier | the same | 6 m |
| team level 6 or the most aggressive defending | the same | 10 to 12 m |
| Gegenpressing, 4 s after losing the ball, or late and behind | the same, from any side | 22 m |

He leaves his own man only if that man is no danger near our last line or somebody takes over. After 2 s he goes on only if the first man is within 5 m.

## 2. The tackle ([defender_tackle](../../src/pes/defender_tackle/README.md))

**Standing or sliding:** the standing tackle is asked first, every frame; the slide every other frame, and only of the two men nearest to the ball.

| makes him bolder | tackle | slide |
|---|---|---|
| Destroyer | 1 | 1 |
| the most aggressive defending | 1 | 2 |
| Pressuring "Aggressive", Tight Marking on his man, late and behind, less than 30 percent stamina | - | 1 each |
| **a yellow card** | **0 in all** | **0 in all** |

- **Standing:** the ball within 2 m of the carrier and both in sight. Not straight from behind (45 degrees, bold 11, boldest any way). Without cover within 10 m only
  while the carrier's touch has just begun. Before a kick his foot has to be there in time.
- **Sliding:** the ball within 4 m, 6.4 m at the boldest, at most 0.5 m high; he runs at 22 km/h, the boldest at 11. From team level 3 on.
- **In his own box only a man of boldness 3 slides.** Nobody slides into an opponent's path.

# The goalkeeper

## 3. When he comes out ([keeper_rush](../../src/pes/keeper_rush/README.md))

- **At a man with the ball:** when he is there first, or his way is less than half of the man's way to the goal. The ball must be nearly in front of the goal, 6.4 m to
  each side; for an **Offensive Goalkeeper 17 m**.
- **For a loose ball:** when the opponent needs 1.2 times as long as he does. An Offensive Goalkeeper goes at 1.1, a Defensive one at 1.3. Not if he needs more than 3.3 s.
- He leaves it to a team-mate who is there 0.5 s before the opponent.
- He does not run into a pass he can read: with GK Awareness 99 in the kicker's last quarter of a second, with 40 never.

## 4. What he saves with ([keeper_save](../../src/pes/keeper_save/README.md))

| ability to catch | catches below | punches below | above that |
|---|---|---|---|
| 40 | 64 km/h, from 20 m 72 | 92 km/h | pushes it away |
| 80 | 68, from 20 m 84 | 104 | pushes it away |
| 99 | 70, from 20 m 90 | 110 | pushes it away |

- 10 percent more for a ball straight at him, 20 percent if it comes from more than 30 m.
- **In the first 0.25 to 0.5 s after an opponent's kick he only pushes the ball away,** the better he catches the shorter.
- With a man at the ball: into the tackle, catch, scoop it up below 0.5 m, punch it above; else clear it, else block.

## Odd, and kept

- Whether a team-mate tackles already is timed by the carrier's motion, not by the team-mate's.
- One player of PES's database, by his number, comes out for balls every other goalkeeper leaves.
- A ball that lies still behind the line divides by zero in PES and counts as going into the goal.

## Not read yet

Who marks whom away from the ball, the covering men, how the last line moves, the block of a shot, a slide's last look at the ball, and for the goalkeeper: whether a
motion of his reaches the ball, where he stands, penalties.
