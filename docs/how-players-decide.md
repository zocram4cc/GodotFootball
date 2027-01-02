# How a computer player decides

What PES 2021 itself does when a player of the computer's makes up his mind: when he thinks, who decides what, what goes into it. For readers who know the
game. Addresses are PES's and are only there to find the code; links lead to the module that holds a rule with all its numbers.

This page covers the chain, the man on the ball, the restarts, and what level, tactics, abilities and skills change. Three pages beside it:

| page | what it answers |
|---|---|
| [how players defend](how-players-defend.md) | where the lines stand, who marks whom, who presses, covers and tackles |
| [how players run](how-players-run.md) | who may start which run, where to, how many at once, what stops it |
| [how the keeper decides](how-the-keeper-decides.md) | when he sets himself, comes out, catches or punches, and what he does with the ball |

Verdicts: **C** read in PES's program, **INF** inferred (mostly the meaning of a value), **OPEN** not understood. A link marked *unchecked* leads to a rule
written by hand from PES's program that has not yet been run beside PES's own function. Read its numbers with more care.

## In short

- Every logic frame (54 a second in the program's data) PES asks each of the 22 men: **think now, or go on with your last order?** The man at the ball
  thinks every frame, a man pressing or waiting for a pass every second frame, most others every third. (C)
- **Off the ball a man hardly decides anything himself.** His team's side hands him an order (press, mark, cover, run...) and he takes it. With no order
  he marks his man or goes to his place. (C)
- **On the ball he decides for himself.** He sets himself a plan, lists what he could do in the order the plan suggests, and does the first thing no rule
  forbids. There are no points. (C)
- **Luck is rare.** It decides some plans, which kind of shot, a few restarts and a penalty save. Whether he shoots is never drawn. (C)
- **The level is mostly a list of switches.** At low levels whole behaviours are missing: runs behind, the second presser, the slide. (C)
- A man who has just been surprised by the ball **waits before he changes what he does**: up to a fifth of a second longer with poor awareness. (C for
  the wait, INF for the awareness term)
- The answer is one **action** out of 127 named ones (BASE_POSITION, PRESS, SHORT_PASS, ...), turned into a **command** (where to, how fast, which kick)
  that the man's body then carries out. (C)

## The chain, from the frame to the command

```
each logic frame, each man                                                    0x140925470 > 0x140928FC0 > 0x1409257B0
└─ his think                                                                  0x140929A00
   ├─ does he think this frame?                                               0x140928710
   │    no: the last order stays                                              0x14092A010
   └─ yes: act                                                                0x14092A340
        ├─ dead ball, restart, training: a scripted action
        ├─ which action?                                                      0x14092C9F0
        │    ├─ goalkeeper: his own brain                                     0x142104C90
        │    ├─ a human pressed a button: that
        │    └─ anybody else: the three thinkers                              0x1421019D0
        │         ├─ the man at the ball                                      0x142110D30
        │         │    └─ passes, attack, plan, list, choice
        │         ├─ or: without it, his side attacking                       0x142111DB0
        │         └─ or: without it, his side defending                       0x1421128D0
        ├─ must he still wait (reaction delay)?  then WAIT_TIMER
        ├─ a few actions are changed on the way (MATCH_UP, PRESS, TACKLE, FEINT)
        └─ action > command                                                   0x1409F5240
```

| step | what it decides | module |
|---|---|---|
| `0x140929A00` | whether there is a think at all (a counter of the match must be 22; what it counts is OPEN) | [think](../src/pes/think/README.md) |
| `0x140928710`, `0x14092A010` | whether this man thinks this frame; keeping the last order if not | [think_cadence](../src/pes/think_cadence/README.md) |
| `0x14092A340`, `0x14092C9F0` | scripted cases, the delay, the last changes; which brain speaks | [think](../src/pes/think/README.md) |
| `0x1421019D0` | which of the three thinkers | [ai_brain](../src/pes/ai_brain/README.md) |
| `0x142110D30` | the man at the ball, step by step | [carrier_think](../src/pes/carrier_think/README.md), [carrier_rounds](../src/pes/carrier_rounds/README.md) *unchecked* |
| `0x142111DB0` | the man while his side has the ball | [side_has_ball](../src/pes/side_has_ball/README.md) |
| `0x1421128D0` | the man while the other side has it | [without_ball](../src/pes/without_ball/README.md) |
| `0x142104C90` | the goalkeeper | [keeper_think](../src/pes/keeper_think/README.md) |

## What they choose, counted

One count per think of a man, over four whole matches of 5 minutes (teams 711 against 701 and 701 against 702 at level 5, 711 against 701 at levels 0 and
2). The counters were temporary and are not in the code.

| action | thinks | | action | thinks |
|---|---|---|---|---|
| BASE_POSITION | 372k | | COVER | 13k |
| MARK | 135k | | SPACE_RUN_CHANCE | 6.7k |
| DRIBBLE (with the ball) | 61k | | PASS_COURSE_CUT (level 5 only) | 5.9k |
| MATCH_UP | 60k | | CENTERING_GET | 3.5k |
| KP_BASE_POSITION | 36k | | ONE_TWO_PASS_RUN | 2.8k |
| NOTHING | 29k | | anything else | 2.7k or less each |

The man on the ball made 59.5k lists of thoughts. 58k times he picked nothing and kept the carry he holds ready. Then: 392 passes to his target, 200
safe passes, 130 passes forward, 82 feints, 64 one-twos, 60 shots, 48 clearances. So almost everything he does with the ball is the
[carry](../src/pes/carrier_dribble/README.md), and a shot or a pass is a rare moment.

## When a man thinks

Where he thinks every n-th frame, the frame and his number in the match decide which (`frame % n == man % n`), so the 22 do not all think at once. (C)

A man a human steers thinks every frame, unless he presses or delays with a reaction delay still running. Anybody else thinks every frame while the ball
is stopped (some stoppages), in the first frame of play and while he has a reaction delay. Otherwise the first of these that fits:

| a man of the field who | thinks every |
|---|---|
| is the man at the ball | frame |
| has a new order he is not yet following, or no order and is not going to his place | frame |
| waits for a pass, breaks the line, delays or presses | 2nd frame |
| runs within 5 m of the opponents' defensive line or beyond, or marks | 3rd frame |
| is ordered to delay, press, mark or face the carrier; or is his side's man for the ball | frame |
| does anything else | 3rd frame |

| a goalkeeper | thinks every |
|---|---|
| throws or punts; or in a save with another's touch, a shot or the ball within 6.5 m | frame |
| has the ball in his third: a shot, within 5 m, or less than 3 s away | frame |
| has the ball in his third otherwise | 2nd frame |
| has the ball elsewhere | 10th frame (about five times a second) |
| is in a save or a jump and none of the above | 9th frame |

A man of the field who neither has the ball nor is the man for it may also be skipped altogether for a frame or two around a mate's pass. A frame without a
think keeps the last command, except that a pass, cross or shot is never carried on. (C; [think_cadence](../src/pes/think_cadence/README.md))

How sharply a man watches is a level from 0 to 7 by his distance to the ball ([alertness](../src/pes/alertness/README.md) *unchecked*), set at once after
the other side hits the ball hard ([reaction](../src/pes/reaction/README.md) *unchecked*).

## Who decides what

| situation | decided by |
|---|---|
| He has the ball, or is about to | he himself ([below](#on-the-ball)) |
| Receiving a pass | PASS_GET comes from his side (INF); how he takes the ball is [first touch](../src/pes/trap_target/README.md) |
| His side has the ball | his side's order, else BASE_POSITION. The orders are mostly [runs](how-players-run.md) |
| The other side has it | his side's order; with none, MARK if he has a man, else BASE_POSITION. See [defending](how-players-defend.md) |
| Goalkeeper | [his own brain](how-the-keeper-decides.md); it wins over the three thinkers, except where it only says receive, press or stand |
| Dead ball | scripted actions; [restarts](#restarts) |
| A human's man | the button pressed, mapped to an action |

## On the ball

In one think the man at the ball does this, in order ([carrier_think](../src/pes/carrier_think/README.md)):

1. He looks: what he sees of every man and every pass, how far the attack is, how pressed he is.
2. In the middle of a kick he goes through with it and thinks of nothing else. With the ball in the other half, a long ball can still become a through
   pass that has just opened ([carrier_kick](../src/pes/carrier_kick/README.md)).
3. He keeps a **carry** ready, so there is always something to do. For 0.1 s after his own kick he thinks of nothing new.
4. He makes a **plan** and asks whether the way to its target is open (a 60 degree cone, 6 to 15 m, at most one opponent in it).
5. He puts his thoughts in an order by the plan, thinks them through and takes the first one **no rule forbids**.

### The plan

He keeps a plan until it is over. Then the plans are asked in this order and the first that may start is his
([carrier_plan](../src/pes/carrier_plan/README.md)). Five of them also need luck: a draw from 0 to 99 must not be above the chance.

| plan | when | chance |
|---|---|---|
| One touch at the goal | a mate's pass comes to him in front of goal at 15 km/h or more | no draw |
| Behind their line | there is a man for it | no draw |
| Shot from outside | in shooting range, before the attack is near the box, the shot free | 70 for a Long Ranger or one of four shooting skills; +40 at stage 2 of the attack; +15 each kicking power and finishing; 5 to 80 |
| Curled shot | near the box on the side that suits his foot | +30 for Incisive Run, +30 for Long-range Curler, +10 each kicking power and finishing; 5 to 70. With neither of the first two, never |
| Go past his man | the attack near the box, facing goal | 40 for a good dribbler; 70 for one of the best or with Double Touch; **only 20 with Speeding Bullet, Incisive Run or Mazing Run, which replaces the 70**; 70 at most |
| Through pass | a mate for it, 3 m or more before the box, not in range | no draw |
| Cross | the ball in a crossing zone | 70 for one of the best long passers, 50 for a good one, else 50 for Cross Specialist, Early Cross, Pinpoint Crossing or Build Up on Long Pass; +20 each kicking power and finishing; 40 to 80 |
| Long ball | not up front yet, no opponent on him, a mate for it | Build Up on Long Pass: 80 when free, 60 or 30 with an opponent near, plus skills; on Short Pass only 10 for each of two skills |
| Change of sides | a mate for it, 5 m or more before the box | no draw |

An ability counts from 70 and gives its full share at 99 (90 for going past a man). All abilities together add at most 45 points, so one playing style
often weighs more than three abilities at 90. **Good dribbler** means the mean of dribbling, speed and acceleration, plus one for each trick skill (3 at
most), reaches 83; **one of the best** 88. A good long passer is the same with lofted pass and three passing skills.

### The order he thinks in

Always first: a coached pattern, **shot, clearance**, feint, a mate who asks for it, a high ball first time, special passes. Then, by plan
([carrier_list](../src/pes/carrier_list/README.md)):

| plan | then |
|---|---|
| none | in front of goal, into space, one-two, forward (not once he is through). Nothing more once close to goal |
| go past, shot from outside, curled shot | in front of goal, into space, cross if out wide, forward, one-two |
| through pass | into space, in front of goal, forward, one-two |
| cross | into space (until 3 m before the box), cross, early cross |
| long ball, change of sides, behind the line | only that |

At the end the long ball, cross and safe pass, if the plan allows. The goalkeeper's list is short (see [his page](how-the-keeper-decides.md)).

**He needs time.** A new pass or clearance must be 1 s old at level 0, then 0.67, 0.5, 0.33, 0.17 s and no time at levels 5 and 6. A new dribble answer
waits 0.67, 0.5, 0.33, 0.17, 0.08 s and then nothing. After a second on the ball nothing waits. A shot never waits.

### The choice

He walks down the list and does the first thing no rule forbids ([carrier_choice](../src/pes/carrier_choice/README.md)):

| about | rule |
|---|---|
| A shot | from outside close range it gives way to a pass into space, if he has one |
| Clearing | he passes instead if a pass into space, forward, long or safe is on, unless opponents are near and no mate is open. A ball in the air, pressed, he clears |
| A pass back | not once he is through, unless the way forward is gone |
| A return pass | not straight back to the man he has it from for 2 s |
| First time | without One-touch Pass or First-time Shot not at levels 0 and 1; above that everybody may |
| A cross | Pinpoint Crossing prefers it to another pass |
| A dribble | turning back (130 degrees off course) with two opponents near: the safe pass instead |

### When he shoots

The same situation always gives the same answer ([carrier_shot](../src/pes/carrier_shot/README.md)). In order:

1. **No shot** if the ball comes badly to him, or his plan still has a target he can reach (unless within 16 m of goal).
2. **He shoots whatever is in the way** within 11 m; with a header within 12 m; within 20 m and 40 degrees when the goalkeeper is down or busy.
3. With the plan for a shot from outside, as soon as he sees some goal and is turned to it.
4. **Close** (18 m, more for a good finisher): half of the way to his aim must be free. Free and over 11 m out he goes nearer first.
5. **In range** (24 m): two thirds free. **From outside the box only** with Knuckle Shot, Dropping Shot, Rising Shot or as Long Ranger.
6. **Farther**: a third free and the keeper more than 25 m from where he aims.
7. **From the side** he weighs distance, angle and turn against finishing: nothing is allowed for it at 80, everything at 105; Dropping Shot or Rising
   Shot count as 15 points.

So finishing mostly moves the edge of close range and decides from the side. He aims at the better of two places, one inside each post. Below level 6 both
places are pulled to one side, up to 1.2 m at level 0. Which shot: curled inside a post (Long-range Curler or a shooting plan, not at levels 0 and 1), a
chip from 10 m on at a keeper off his line (from level 3), a knuckle shot 10 times in 100 with the skill, a volley (ball above 0.7 m, within 8 m) 65 in
100, else plain.

### What he sees of a pass

All passes, the cross and the clearance rest on these marks ([carrier_passes](../src/pes/carrier_passes/README.md)).

- A mate cannot get the ball if he is offside 0.3 s from now, off the pitch, down, handling the ball or injured.
- **The one opponent who leaves a pass least room decides its openness**, 0 to 5. In a 5 m band along the way, or within 1 m of its line (1.5 m
  sliding), there is none. Farther out his reach grows with the square of the ball's way to him, so a man far along the pass guards more of it.
- A hard pass (first time, turned away, bouncing, crowded) makes every opponent reach farther. Low Pass 99 takes 30 percent off that, 80 nothing.
  One-touch Pass halves the first-time part.
- A pass into space goes 8 to 13 m ahead of the mate, more the faster he runs.

### Which pass

| pass | who gets it, and what must be right | module |
|---|---|---|
| In front of goal | a mate 5 to 30 m away who in half a second stands straight before goal, within 15 m, open; of several, the one with most room. Not if he has 20 m of free way himself | [carrier_in_front](../src/pes/carrier_in_front/README.md) |
| Into space | a place within 15 m of goal or behind their line; the mate at least as good a receiver as he; the team's Attacking Area picks the widest or the most central | [carrier_space](../src/pes/carrier_space/README.md) |
| Forward to feet | mates 6 to 45 m away within 30 degrees of his course: **the farthest forward** (a Classic No. 10 before all), no opponent within 1.5 m of him (5 m at the back) | [carrier_forward](../src/pes/carrier_forward/README.md) |
| Forward into space | 5 to 20 m, onside, the mate 2 m nearer the place than any opponent | [carrier_forward](../src/pes/carrier_forward/README.md) |
| One-two | a pass to feet becomes one if he can run on past a man and the mate can give it back (3 to 20 m, turned at most 120 degrees) | [carrier_one_two](../src/pes/carrier_one_two/README.md), [carrier_one_two_pass](../src/pes/carrier_one_two_pass/README.md) (choice of mate *unchecked*) |
| Safe | when pressed: into space to a mate running with the attack, else to feet, 5 to 40 m, through a row of tests on turn, distance and room | [carrier_safe_pass](../src/pes/carrier_safe_pass/README.md) (partly *unchecked*) |
| Long ball | the plan's man, or one PES finds; to feet if open, else high | [carrier_long_ball](../src/pes/carrier_long_ball/README.md) |
| Change of sides | with that plan, a high pass to its man at least 20 m away and within 60 degrees of his facing | [carrier_change_sides](../src/pes/carrier_change_sides/README.md) |
| Behind the line | the plan's man: to his feet if he can get it, else carry toward him | [carrier_to_target](../src/pes/carrier_to_target/README.md) |
| Who asks | the first man who calls for it and could have it | [carrier_asked_for](../src/pes/carrier_asked_for/README.md) |
| High ball first time | the mate nearest the ball; a runner gets it into space | [carrier_high_ball](../src/pes/carrier_high_ball/README.md) |
| Clearance | only in danger | [carrier_clear](../src/pes/carrier_clear/README.md) |

**A cross** ([carrier_cross](../src/pes/carrier_cross/README.md)): only in the other half, facing within 130 degrees of the middle, no opponent within
5 m ahead of the ball. To a man's head when an opponent marking him within 10 m is shorter than he is (by 10 cm, INF); into space when the man will
be within 30 m and at most 8 m farther up than the crosser.
**An early cross** ([carrier_early_cross](../src/pes/carrier_early_cross/README.md)): he runs on first if the way up is free; he crosses early only if
the team wants it, has Centring Targets or builds with long passes, or he has Pinpoint Crossing or Early Cross.

Further questions PES asks about a pass: how open one pass is ([pass_openness](../src/pes/pass_openness/README.md) *unchecked*), three scores for every
man ([pass_scores](../src/pes/pass_scores/README.md) *unchecked*), where a pass starts ([pass_start](../src/pes/pass_start/README.md) *unchecked*), a
long ball's man and whether a kick turns too far to be played ([pass_checks](../src/pes/pass_checks/README.md) *unchecked*), a mark from 0 to 100 for
playing into an area ([cross_rating](../src/pes/cross_rating/README.md) *unchecked*), whether he may play a given kick
([kick_allowed](../src/pes/kick_allowed/README.md) *unchecked*), and whether he is running away free
([carrier_away](../src/pes/carrier_away/README.md) *unchecked*).

### Dribble and feints

The carry ([carrier_dribble](../src/pes/carrier_dribble/README.md), its searches in [dribble_ways](../src/pes/dribble_ways/README.md) *unchecked*):

1. The last answer stays for 0.2 s.
2. May he just leave the ball to run? Only in the opponents' half (not its last 20 m), a ball going forward at 40 to 60 km/h, an opponent coming, a
   mate just ahead who can take it.
3. Else he picks the direction of least danger: 72 directions, 15 points each out to 10 m, opponents taken where they will be.
4. Turning more than 60 degrees he checks for room: an opponent within 3 to 6 m on that side turns him 100 degrees away.
5. Facing his course with nobody close he may do a move on the spot. With Scissors Feint or the Trickster style it is a feint.
6. Else he may go past a man, if he faces his course, at most two men stand in the lane and his plan or his grade allows it.
7. Else he carries on in one of a few ways.

A feint is on every list; once in it he carries the ball where it was aimed ([carrier_feint](../src/pes/carrier_feint/README.md)). A slow skilled man
close to goal with an opponent running across him may turn the ball behind that run
([carrier_cross_behind](../src/pes/carrier_cross_behind/README.md) *unchecked*). What a man does with a ball on its way to him is
[touch_choice](../src/pes/touch_choice/README.md) *unchecked*. The way his body takes a turn is [turning_path](../src/pes/turning_path/README.md)
*unchecked*.

## Restarts

Who plays a stoppage and where the ball goes is the judge's ([restart](../src/pes/restart/README.md); the spot:
[restart_spot](../src/pes/restart_spot/README.md) *unchecked*).

**Who takes it** ([set_pieces](../src/pes/set_pieces/README.md)):

| restart | taker |
|---|---|
| kick-off | the man whose place is nearest the other goal; a central man counts 12 m nearer, wide men 15 m farther |
| throw-in | nearest full back or midfielder; a full back throws unless another is 20 m nearer |
| goal kick | the goalkeeper |
| corner | the game plan's man, else the best at it |
| penalty | the game plan's man, else the best at it |
| free kick | the game plan's man (short ones under 32 m, long under 60 m), else whoever stands at the ball, the keeper near his own goal, a defender in the own half, the nearest non-forward from over 60 m, else the best |

**What he plays** ([restart_kicks](../src/pes/restart_kicks/README.md) *unchecked*, reached through
[carrier_restart_kick](../src/pes/carrier_restart_kick/README.md)):

| restart | what he does |
|---|---|
| kick-off | after 0.5 s, a pass to the mate nearest a spot 15 m back |
| goal kick | looks for 1 s, takes a first choice, holds, takes a second, at last kicks long |
| penalty | shoots after 1 s |
| throw-in | to the chosen man after 1.5 s, else the nearest free mate; gives up waiting after 3 s (2 s if called) |
| corner | short 50 times in 100 for a side that builds up short, else 10; otherwise a cross after 3.5 s |
| free kick | after 3 s: shoots within range (farther with one skill), else crosses from out wide, else passes. If none of that finds a man he does nothing until 4 s have passed (2 s if called on), then plays the first mate he can reach, for 2 s more only an open one; after that, or at once if called on, he gives it to the second man of a two-man kick or hits it away |

**The wall** stands 9.15 m from the ball, six men in front of the box near the middle, fewer the farther and the wider, none from 40 m. The men come from
the end of the line-up (number 11 first).

**Everybody else** is placed and walked by rules not yet compared: [restart_place](../src/pes/restart_place/README.md),
[restart_stand](../src/pes/restart_stand/README.md), [restart_stand_supportplace](../src/pes/restart_stand_supportplace/README.md),
[restart_walk](../src/pes/restart_walk/README.md), [restart_facing](../src/pes/restart_facing/README.md),
[restart_part](../src/pes/restart_part/README.md), [restart_motion](../src/pes/restart_motion/README.md),
[restart_action](../src/pes/restart_action/README.md), [restart_asks](../src/pes/restart_asks/README.md),
[restart_deep_in_our_end](../src/pes/restart_deep_in_our_end/README.md) (all *unchecked*). Marking at corners and free kicks is on the
[defending page](how-players-defend.md#at-corners-and-free-kicks).

## What changes it

### The match level, 0 (weakest) to 6

The level is what the menu's difficulty sets for the computer's side. PES keeps a table of it inside the program and each rule asks its own row
(values: [the AI report](re/pes-re-carrier-ai.md), section 7). Level 3 is Professional.

| what changes | levels | where |
|---|---|---|
| A new pass or clearance must age | 1, 0.67, 0.5, 0.33, 0.17 s, then 0 from level 5 | [carrier_list](../src/pes/carrier_list/README.md) |
| A new dribble answer must age | 0.67, 0.5, 0.33, 0.17, 0.08 s, then 0 | same |
| The man facing the carrier ever presses | from 1 | [match_up](../src/pes/match_up/README.md) |
| Diagonal runs | from 1 | [runs](../src/pes/runs/README.md) |
| Chance runs and second-line runs | from 2 | same |
| First-time pass or shot without the skill | from 2 | [carrier_choice](../src/pes/carrier_choice/README.md) |
| Curled shot | from 2 | [carrier_shot](../src/pes/carrier_shot/README.md) |
| Chip | from 3 | same |
| Counter runs | from 3 | [runs](../src/pes/runs/README.md) |
| A second man at the carrier | from 3; at 6 help is always wanted | [defender_press](../src/pes/defender_press/README.md) |
| Slide tackle | from 3 | [defender_tackle](../src/pes/defender_tackle/README.md) |
| One-two runs at once | never at 0 and 1; none at 2 and 3 except one with the attack in the middle or at the front or the team attacking; 1 at 4; 2 at 5 and 6 (never above 2) | [carrier_one_two](../src/pes/carrier_one_two/README.md) |
| Length of the team without the ball | 10, 7.5, 5, 2.5 m longer at levels 0 to 3 | [team_lines](../src/pes/team_lines/README.md) |
| Lines close up by the own box | hardly at 0 and 1 | [line_width](../src/pes/line_width/README.md) |
| A marker looks at his man again | 60, 40, 20, 12, 12 frames later at 0 to 4; not later at 5 and 6 | [mark_place](../src/pes/mark_place/README.md) |
| A marker stands off | 4, 3, 2, 1.5, 1 m more room at 0 to 4 | same |
| Shot aim | pulled to one side below 6, up to 1.2 m | [carrier_shot](../src/pes/carrier_shot/README.md) |

The data file whose name suggests difficulty (`cpuLevel`) is read by nothing that was found ([atlas](atlas/cpuLevel.md)).

### Tactics and instructions

| setting | what it changes | where |
|---|---|---|
| Attack level (0 to 4; the computer's coach moves it by score and clock) | height and width of the lines, how far forwards and full backs stand, cover, runs at once, overlaps, one-twos | [defending](how-players-defend.md), [running](how-players-run.md), [computer_coach](../src/pes/computer_coach/README.md) |
| Defensive Style (Frontline Pressure, All-out Defence) | line height and length; when a second presser is wanted | [team_lines](../src/pes/team_lines/README.md), [defender_press](../src/pes/defender_press/README.md) |
| Defensive Line 1 to 10 | height of the back line, how far up cover is given | [team_lines](../src/pes/team_lines/README.md), [defender_cover](../src/pes/defender_cover/README.md) |
| Compactness | length and width of the block | [team_lines](../src/pes/team_lines/README.md), [line_width](../src/pes/line_width/README.md) |
| Containment Area | where a second man closes in on a shut-in carrier | [defender_press](../src/pes/defender_press/README.md) |
| Pressuring Aggressive, Tight Marking | bolder tackles; help wanted | [defender_tackle](../src/pes/defender_tackle/README.md) |
| Build Up | long balls and crosses, short corners, how far support stands (up to 4 m more on Long Pass) | [carrier_plan](../src/pes/carrier_plan/README.md), [support](../src/pes/support/README.md) |
| Support Range | support up to 3 m farther; everybody else kept farther from the ball | [support](../src/pes/support/README.md) |
| Attacking Area | which mate gets the ball into space; counter runners on that side are worth 1.2 times | [carrier_space](../src/pes/carrier_space/README.md), [counter_run](../src/pes/counter_run/README.md) |
| Gegenpress, Swarm the Box, Deep Defensive Line, Counter Target | pressing and lines | [defending](how-players-defend.md) |
| Tiki-Taka, Attacking Full Backs, False Full-backs, Centring Targets | runs, overlaps, early crosses | [running](how-players-run.md) |
| Man marking, set-piece takers | who marks, who kicks | [marking](../src/pes/marking/README.md), [set_pieces](../src/pes/set_pieces/README.md) |

Positioning did nothing in the line and support rules read.

### Abilities

| ability | where it enters |
|---|---|
| Finishing, kicking power | chances of the shot, curled shot and cross plans (up to 10 to 20 points each); finishing also the close range and the shot from the side |
| Dribbling, speed, acceleration | the dribbler's grade; chance of going past a man |
| Speed, Acceleration, stamina | top pace, how fast he gets there ([running](../src/pes/running/README.md)); under 30 percent stamina a defender is bolder in the slide |
| Physical Contact | going past a man; slows an opponent shoulder to shoulder |
| Lofted pass | long passer's grade, long ball chance |
| Low Pass | easier hard passes (80 to 99); more turn allowed first time (over 70) |
| Height, jump, heading | marking at set pieces; a cross to the head |
| Fit with the captain or with the man | a newly given mark or cover waits up to 60 frames less or more |
| A marking ability (which is OPEN) | how often a marker looks at his man |
| Offensive, Defensive Awareness | reaction delay, up to 0.2 s (INF) |
| GK Awareness, GK Catching, keeper rating | [the keeper](how-the-keeper-decides.md) |
| Stamina on the ball | nothing found |

### Skills

| skill | where it enters |
|---|---|
| One-touch Pass, First-time Shot | first-time play at low levels; One-touch Pass also makes first-time passes easier |
| Pinpoint Crossing | cross plan; prefers a cross; early cross |
| Weighted Pass, Low Lofted Pass | long ball plan; a passer with Weighted Pass lets a runner go farther ahead |
| Long-range Curler | curled shot plan and curled shot |
| Knuckle, Dropping, Rising Shot | shots from outside the box; shot from the side (Dropping, Rising) |
| Double Touch and the trick skills | going past a man; dribbler's grade |
| Scissors Feint | feint on the spot |
| GK Long Throw, GK Low Punt | how the keeper gives the ball |
| Our skills Lurker, Storming Full Back, Sweeper Keeper, All Out | goal-get runs, overlaps, coming out, pace ([player_skills](../src/pes/player_skills/README.md)) |

### Playing styles

| style | where it enters |
|---|---|
| Classic No. 10 | gets the forward pass first; one more run of a kind may be under way while he has the ball |
| Long Ranger, Long Ball Expert, Early Cross, Incisive Run, Speeding Bullet, Mazing Run, Trickster (COM styles) | plans and feints, as above |
| Cross Specialist | cross plan |
| Destroyer | bolder tackle and slide |
| Hole Player, Orchestrator | second-line run: the first may go, the second never |
| Fox in the Box, Post Player | post play |
| Goal Poacher, Prolific Winger, Target Man, Creative Playmaker | who may make a chance run |
| Full-back styles | overlaps, how far ahead a full back runs |
| Offensive, Defensive Goalkeeper | how far he comes out |

## Chance

The man at the ball draws little. Plans need luck, but the draw is not taken anew each time he thinks. PES draws one number a frame for the whole match
(`0x140435EF0`, from the match's generator, stream 2). When a man's brain for the ball starts he **keeps the number of that frame** (`0x14063A490`), and
each plan's draw is made from his number and the plan's own seed. So while he stays at the ball a plan gets the same answer every time; two men, or the
same man on another occasion, hold different numbers. (C)

Other draws: knuckle or volley, the computer coach's tactics at kick-off, short corners and a two-man free kick (by the match's tick), the keeper at a
penalty. No draw decides anything in the marking, pressing, covering, tackling or saving choices read. (C)

## Odd or dead in PES itself

All of this is PES's own, kept as it is. A rule that "never holds" has been read so in the program.

| what | where |
|---|---|
| Line break and pulling-away runs have limits but nobody may ever make them | [runs](../src/pes/runs/README.md) |
| "Another man already runs to the same depth" answers no every time: its loop needs the man to have a word from the coach, and it is only reached without one | [stop_first](../src/pes/stop_first/README.md) (`0x14068BD90`) *unchecked* |
| "Too far from the ball" compares metres with 38 squared | [stop_list](../src/pes/stop_list/README.md) |
| Switches that always answer yes (`0x140CA1A50`) stand in front of runs and pressing | [chance_who](../src/pes/chance_who/README.md), [match_up](../src/pes/match_up/README.md) |
| "Is marking worth it" always answers 5: a man with a man to mark always marks | [without_ball](../src/pes/without_ball/README.md) |
| The second presser's goal-kick case never comes true | [defender_press](../src/pes/defender_press/README.md) |
| The keeper's long pass asks for "10 m higher" after "5 m higher": never true. His short pass looks for the best mate and keeps the first | [keeper_mate](../src/pes/keeper_mate/README.md) *unchecked* |
| The high pass forward hardly ever happens: a distance is compared with a squared one | [carrier_forward](../src/pes/carrier_forward/README.md) |
| Several shot distances are compared with their own squares: an "opponent on him" meant for 2.5 m reaches 6.25 m | [carrier_shot](../src/pes/carrier_shot/README.md) |
| A mate beside him on the same way is refused within 2.8 m, surely meant 8 | [carrier_space](../src/pes/carrier_space/README.md) |
| Whether a mate's pass into space is blocked is asked with the crosser's number | [carrier_cross](../src/pes/carrier_cross/README.md) |
| The room a dribbler asks for is worked out with his number where his team's direction belongs; two ways of carrying can never be reached | [carrier_dribble](../src/pes/carrier_dribble/README.md) |
| Between two safe passes the room to his own side is measured, not to opponents | [carrier_safe_pass](../src/pes/carrier_safe_pass/README.md) |
| Whether a mate already tackles is timed by the carrier's motion. Aggression plays no part in tackling | [defender_tackle](../src/pes/defender_tackle/README.md) |
| The man left up front is held back by ball position times attack direction: for one of the two teams this looks behind him | [defender_cover](../src/pes/defender_cover/README.md) |
| Who leads the forward line: PES never keeps the best it found, so the last forward in the squad order leads | [line_places](../src/pes/line_places/README.md) |
| "Played away" is meant to need 30 km/h; divided by the frame rate, any rolling ball is fast enough | [team_lines](../src/pes/team_lines/README.md) |
| A ball at an opponent's feet is never "far to the side" for the keeper: compared with 47 m | [keeper_rush](../src/pes/keeper_rush/README.md) |
| M. Neuer is known by his number and comes out where no other keeper does | same |
| A wall's "tallest first" has a distance limit of 1024 m, surely meant 32 m (INF) | [set_pieces](../src/pes/set_pieces/README.md) |
| "Early in the second half" means its first 15 minutes | [match_up](../src/pes/match_up/README.md) |
| Values worked out and never used: course angles and a cover line, answers of several questions, a table fetched and not read | [match_up](../src/pes/match_up/README.md), [marking](../src/pes/marking/README.md), [mark_place](../src/pes/mark_place/README.md) |

## What comes out

An action id (names at `0x1434A4D50`, for example 1 BASE_POSITION, 17 WAIT_TIMER, 22 SHORT_PASS, 52 PRESS, 54 MARK) and from it a command: target place,
speed class, kick kind and receiver. The command goes to the man's movement, which picks motions for it ([footwork](../src/pes/footwork/README.md),
[running](../src/pes/running/README.md), keeping clear of mates: [avoidance](../src/pes/avoidance/README.md)) and plays the kick
([kick speed](../src/pes/kick_speed/README.md), [error](../src/pes/kick_error/README.md)).

## Open

1. What the match's counter at `+0x11B0` counts: a man thinks only while it is 22. The restart's placing step compares the same byte with 20.
2. Orders: marking, pressing, covering and the runs are known writers. Where "delay", "cut the pass course" and "run to the line" come from, and each
   order's extra data, are not settled.
3. Kinds of thought still translated: a coached move, a pattern and one without a name (kind 12).
4. **A flag PES never sets.** Letting the ball run on (`0x142131810`) writes two words and one flag of its answer but not the byte before the flag. The
   command giver (`0x14210E880`) copies that byte into the command (`+0x3B`), so the flag is whatever lay on the stack. What reads it is not traced. A
   function written by hand that runs earlier on the same stack leaves other things there, which only a whole match shows.
5. Where exactly a goalkeeper stands with nothing happening ([goal_arc](../src/pes/goal_arc/README.md) reads like it, INF).
6. Which ability drives the wait for counter and goal-get runs and the marker's looks; several skill numbers, the coach's "tactic 1", and two team flags
   that change runs and the keeper's throws.
7. The reaction delay itself (`0x1405027A0`) is still translated.
8. The rules marked *unchecked* on these pages still have to be run beside PES's.
