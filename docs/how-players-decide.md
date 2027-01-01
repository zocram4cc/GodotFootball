# How a computer player decides

What PES 2021 itself does when a player of the computer's makes up his mind: when he thinks, which part decides what, and what goes into it. For readers who
know football and some C++. Addresses are PES's and are only there to find the code.

Verdicts: **C** read in PES's program, **INF** inferred (mostly the meaning of a value), **OPEN** not understood.

## In short

- Every logic frame (54 a second in the program's data) PES asks each of the 22 men: **think now, or go on with your last order?** The man at the ball, and a
  man with a new order, think every frame; a man pressing or waiting for a pass every second frame; most others every third; a goalkeeper with the ball far
  away about five times a second. (C)
- **Off the ball a man hardly decides anything himself.** His team's side hands him an order (press, mark, run, hold your place...) and he takes it. With no
  order he marks his man or goes to his place. (C)
- **On the ball he decides for himself:** he looks at the passes, sets himself a plan, lists what he could do in the order the plan suggests, and does the first
  thing no rule forbids. There are no points. (C)
- A man who has just been surprised by the ball **waits before he changes what he does**: up to a fifth of a second longer with poor awareness. (C for the
  wait, INF for the awareness term)
- The answer is one **action** out of 127 named ones (BASE_POSITION, PRESS, SHORT_PASS, ...), turned into a **command** (where to, how fast, which kick) that
  the man's body then carries out. (C)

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
        │         │    └─ passes, attack, plan, list, choice                  0x14211D710, 0x1421111B0, 0x14210F110
        │         ├─ or: without it, his side attacking                       0x142111DB0
        │         └─ or: without it, his side defending                       0x1421128D0
        ├─ must he still wait (reaction delay)?  then WAIT_TIMER
        ├─ a few actions are changed on the way (MATCH_UP, PRESS, TACKLE, FEINT)
        └─ action > command                                                   0x1409F5240
```

| part | what it decides | state |
|---|---|---|
| `0x140929A00` | whether there is a think at all (a counter of the match, `+0x11B0`, must be 22; what it counts is OPEN); calls the rest; the goalkeeper's marks on a ball that comes at him | [readable](../src/pes/think/README.md) |
| `0x140928710` | whether this man thinks this frame | [readable](../src/pes/think_cadence/README.md) |
| `0x14092A010` | keeping the last order, and clearing it when his motion has moved on | [readable](../src/pes/think_cadence/README.md) |
| `0x14092A340` | the scripted cases, the reaction delay, the last changes, making the command | [readable](../src/pes/think/README.md) |
| `0x14092C9F0` | which of the brains speaks, and when the current action is kept until it is finished | [readable](../src/pes/think/README.md) |
| `0x1421019D0` | which of the three thinkers | [readable](../src/pes/ai_brain/README.md) |
| `0x142110D30` | the man at the ball: the order of the steps below | [readable](../src/pes/carrier_think/README.md) |
| `0x14211D710` | the step that makes his plan, and whether his way there is open | [readable](../src/pes/carrier_think/README.md) |
| `0x14211E2D0` | which plan | [readable](../src/pes/carrier_plan/README.md) |
| `0x1421111B0` | the order in which he thinks of things | [readable](../src/pes/carrier_list/README.md) |
| `0x14210F110` | which of them he does | [readable](../src/pes/carrier_choice/README.md) |
| the thoughts themselves | shot, pass forward, into space, in front of goal, what he sees of each pass | [shot](../src/pes/carrier_shot/README.md), [forward](../src/pes/carrier_forward/README.md), [space](../src/pes/carrier_space/README.md), [in front](../src/pes/carrier_in_front/README.md), [passes](../src/pes/carrier_passes/README.md) |
| more thoughts | [carry](../src/pes/carrier_dribble/README.md), [safe pass](../src/pes/carrier_safe_pass/README.md), [to the man aimed for](../src/pes/carrier_to_target/README.md), [who asks for it](../src/pes/carrier_asked_for/README.md), [long ball](../src/pes/carrier_long_ball/README.md), [early cross](../src/pes/carrier_early_cross/README.md), [side change](../src/pes/carrier_change_sides/README.md), [one-two](../src/pes/carrier_one_two_pass/README.md), [clearance](../src/pes/carrier_clear/README.md), [feint](../src/pes/carrier_feint/README.md), [cross](../src/pes/carrier_cross/README.md), [high ball first time](../src/pes/carrier_high_ball/README.md), [at a restart](../src/pes/carrier_restart_kick/README.md) |
| the goalkeeper's thoughts | [clearing](../src/pes/carrier_keeper_clear/README.md), [short pass](../src/pes/carrier_keeper_short/README.md), [long pass](../src/pes/carrier_keeper_pass/README.md), [carry](../src/pes/carrier_keeper_carry/README.md) |
| the other thoughts | those of a coached move, of a pattern and one without a name (kind 12) | translated |
| `0x142111DB0` | the man while his side has the ball | [readable](../src/pes/side_has_ball/README.md) |
| `0x1421128D0` | the man while the other side has it | [readable](../src/pes/without_ball/README.md) |
| `0x142104C90` | the goalkeeper | [readable](../src/pes/keeper_think/README.md), with [rushing out](../src/pes/keeper_rush/README.md) and [saves](../src/pes/keeper_save/README.md) |
| `0x14210DD60` | the man in the middle of a kick | translated |
| `0x1406295A0` | what MATCH_UP (facing the carrier) becomes: stand off or go at him | [readable](../src/pes/match_up/README.md) |

## What they choose, counted

Counted by temporary counters in the code by hand, never committed: four whole matches of 5 minutes (teams 711 v 701 seed 5 and 701 v 702 seed 3 at
level 5, 711 v 701 seed 5 at levels 0 and 2), one count per think of a man (summed over the four):

| action | thinks | | action | thinks |
|---|---|---|---|---|
| BASE_POSITION | 372k | | COVER | 13k |
| MARK | 135k | | SPACE_RUN_CHANCE | 6.7k |
| DRIBBLE (with the ball) | 61k | | PASS_COURSE_CUT (level 5 only) | 5.9k |
| MATCH_UP | 60k | | CENTERING_GET | 3.5k |
| KP_BASE_POSITION | 36k | | ONE_TWO_PASS_RUN | 2.8k |
| NOTHING | 29k | | anything else | 2.7k or less each |

Whose brain answered: the three of the men of the field 740k times (attacking without the ball 351k, defending 389k), the goalkeeper's 44k.

The man on the ball made 59.5k lists of thoughts. What he picked from them: nothing 58k times (he keeps the carry he holds ready), a pass to his
target 392, a thought without a name (kind 24) 239, a safe pass 200, a pass forward 130, a feint 82, a one-two 64, a shot 60, a clearance 48; the
rest less often. So almost everything he does with the ball is the [carry](../src/pes/carrier_dribble/README.md), and a shot or a pass is a rare
moment.

## When a man thinks

`0x140928710` answers for every man, every frame. Where he thinks every n-th frame, the frame and his number in the match decide it (`frame % n == man % n`),
so the 22 do not all think at once. (C)

**A man a human steers** thinks every frame, unless he presses or delays and still has a reaction delay. (C)

**Anybody else** thinks every frame when the ball is dead (some stoppages), in the first frame of play (outfield), on the first call of all, and while he has a
reaction delay (outfield). Otherwise, for a man of the field the first of these that fits:

| he | how often |
|---|---|
| is the man at the ball (his brain for the ball is on) | every frame |
| has a new order he is not yet following, or no order and is not yet going to his place | every frame |
| waits for a pass, breaks the line, delays or presses | every 2nd frame |
| marks | every 3rd frame |
| is ordered to delay, press, mark or face the carrier; or is the side's man for the ball | every frame |
| does anything else | every 3rd frame |

and for a goalkeeper:

| the situation | how often |
|---|---|
| he throws or punts the ball out; or in a save, a shot, the ball within a few metres | every frame |
| the ball is in his third | every frame or every 2nd, by how long the ball needs to him (INF) |
| the ball is elsewhere | every 10th frame; every 9th in some states |

A frame without a think keeps the last command (`0x14092A010`). (C)

## Who decides what

| situation | decided by |
|---|---|
| He has the ball, or is about to | the man at the ball (`0x142110D30`): he decides himself |
| Receiving a pass | his action PASS_GET comes from his side (INF); how he takes the ball is [first touch](../src/pes/trap_target/README.md) and [its permission](../src/pes/trap_permission/README.md) |
| His side has the ball | a man of the field: his side's order, else BASE_POSITION. The goalkeeper: where he waits, and whom he throws or punts to ([side_has_ball](../src/pes/side_has_ball/README.md)) |
| The other side has it | his side's order; with none, MARK if he has a man to mark, else BASE_POSITION (`0x1421128D0`) |
| Goalkeeper | his own brain (`0x142104C90`). What it says wins over the thinkers above, except where they say PASS_GET or PRESS (and two of the keeper's own) |
| Dead ball | scripted actions for the taker and the others, see [restarts](../src/pes/restart/README.md) and [set pieces](../src/pes/set_pieces/README.md) |
| A human's man | the button pressed, mapped to an action |

The **orders** of a side come from the team's side of the AI, which is partly readable: [who presses](../src/pes/defender_press/README.md),
[the three lines](../src/pes/team_lines/README.md), [their width](../src/pes/line_width/README.md), [places in them](../src/pes/line_places/README.md),
[support](../src/pes/support/README.md), [runs](../src/pes/runs/README.md) ([chance](../src/pes/chance_run/README.md), [who may](../src/pes/chance_who/README.md), [counter](../src/pes/counter_run/README.md), [the named](../src/pes/counter_named/README.md), [second line](../src/pes/second_line_run/README.md), [goal get](../src/pes/goal_get/README.md), [centering get](../src/pes/centering_get_choose/README.md) and [its stop](../src/pes/centering_get_stop/README.md)), [who marks whom](../src/pes/marking/README.md). Which of them writes which order is **OPEN**.

A run without the ball ends by one rule four kinds of run share, [run_stop](../src/pes/run_stop/README.md): the ball coming to him, the line, the
man on the ball turning from him, another man doing the same job.

### Who marks whom

Every frame a computer team without the ball pairs its men with theirs (`0x140534A20`). The passes run in this order, and a later one only places who is still
free or still unmarked. (C)

| | pass | what it does |
|---|---|---|
| 1 | `0x140531490` | which of ours may mark at all |
| 2 | `0x140531810` | the man on the ball gets somebody to face him, and the team sheet's man-marks ([who presses](../src/pes/defender_press/README.md)) |
| 3 | `0x140531260` | how deep the back line stands |
| 4 | `0x1405325E0` | which of their men need a marker, the most advanced first |
| 5 | `0x14052F4F0` | the men the plan sets to man marking take the nearest |
| 6 | `0x140530320` | at a corner or a free kick by our box: the best of ours in the air against theirs |
| 7 | `0x14052F720` | last time's marker keeps his man, or a nearer free one takes him over |
| 8 | `0x140532F70` | everybody left gets the nearest of ours, who may be taken off another man |

A man given a new opponent may be told only after a wait of up to 60 frames, the shorter the better he plays with the captain (`0x1405346E0`).

## What goes in

| input | where it enters | what it changes | verdict |
|---|---|---|---|
| Ball: place, speed, events | think cadence; passes; plans; reaction delay | a man near it thinks more often; every new ball event starts a delay | C |
| All 22: place and speed | passes, space, shot, tackle | which passes are open, whether a shot has a free way | C |
| His motion and animation | `0x14092C9F0` | a kick, save or fall under way is finished first | C |
| His side's order | the thinkers without the ball | what he does without the ball | C |
| Attributes | [plan](../src/pes/carrier_plan/README.md), [shot](../src/pes/carrier_shot/README.md), [passes](../src/pes/carrier_passes/README.md) | chance of a plan, how wide the close range is, how far opponents reach a pass | C |
| Offensive / Defensive Awareness | reaction delay (`0x1405027A0`) | up to 0.2 s of waiting | INF |
| Skills | plan, shot, choice | which plans he may start, which passes and shots | C |
| Playing style | plan, [pass forward](../src/pes/carrier_forward/README.md) | a plan's chance; who is passed to first | C |
| Team settings (Build Up, Attacking Area, attack level) | plan, space pass, one-two | long balls and crosses, wings or middle, how many run | C |
| Team level (0 to 6, the difficulty) | [list](../src/pes/carrier_list/README.md), choice, shot | how long a thought takes (1 s down to none), no curled or chip shots at low levels | C |
| Stamina | [running](../src/pes/running/README.md), [tackle](../src/pes/defender_tackle/README.md) | top speed; when a man of the computer's slides. Nothing on the ball found | C, OPEN |
| Chance | [plan](../src/pes/carrier_plan/README.md), shot | see below | C |

## Chance

The man at the ball draws little. Plans need luck, but the draw is not taken anew each time he thinks. PES draws one number a frame for the whole match
(`0x140435EF0`, from the match's generator, stream 2). When a man's brain for the ball starts, he **keeps the number of that frame** (`0x14063A490`), and each
plan's draw is made from his number and the plan's own seed. So while he stays at the ball a plan gets the same answer every time; two men, or the same man on
another occasion, hold different numbers, and two situations that look alike can be decided differently. (C)

Whether he shoots is never drawn; which shot it is (knuckle, volley) uses another number of the frame's draw. No draw was found in the parts without the ball.
(C for the thinkers read; OPEN for the goalkeeper's brain)

## What comes out

An action id (names at `0x1434A4D50`, for example 1 BASE_POSITION, 17 WAIT_TIMER, 22 SHORT_PASS, 52 PRESS, 54 MARK) and from it a command: target place,
speed class, kick kind and receiver. The command goes to the man's movement, which picks motions for it ([footwork](../src/pes/footwork/README.md),
[running](../src/pes/running/README.md)) and plays the kick ([kick speed](../src/pes/kick_speed/README.md), [error](../src/pes/kick_error/README.md)).

## Open

1. What the match's counter at `+0x11B0` counts: a man thinks only while it is 22. The restart's placing step compares the same byte with 20 (`0x14044A2D2`).
2. Which team module writes which order, and the meaning of each order's extra data.
3. The kinds of thought still translated: a coached move, a pattern and one without a name (kind 12).
4. **A flag PES never sets.** The thought "pass into space" (`0x142131810`) writes two words and one flag of its answer, but not the byte before the flag
   (byte 8 of the record it hands `0x142119E00`); the command giver (`0x14210E880`) copies that byte into the command (`+0x3B`). So the flag is whatever
   lay on the stack there. What reads it is not traced. Two bytes of padding after it are only carried along. It matters for the rewrite: a function
   written by hand that runs earlier on the same stack leaves other things there, and no check of that function or of the pass shows it; only a whole
   match does. That is why the rewritten spine calls translated functions at PES's own stack depth.

Written by hand but not yet built or compared (01-01-27): [chance_worth](../src/pes/chance_worth/README.md), [counter_may](../src/pes/counter_may/README.md), [receiver_room](../src/pes/receiver_room/README.md), [pass_scores](../src/pes/pass_scores/README.md), [box_arrival](../src/pes/box_arrival/README.md), [goal_line_reach](../src/pes/goal_line_reach/README.md), [mark_rate](../src/pes/mark_rate/README.md), [go_for_ball](../src/pes/go_for_ball/README.md), [contest_ball](../src/pes/contest_ball/README.md), [wing_pair](../src/pes/wing_pair/README.md), [state_break](../src/pes/state_break/README.md), [order_value](../src/pes/order_value/README.md), [level_lean](../src/pes/level_lean/README.md).
