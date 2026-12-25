# tackle.o (constant_player.bin)

**What it governs.** The standing tackle and the shoulder charge: when a defender without help dares one, from which side of the carrier it may start,
how far its motion may bend and slide towards the ball, and whether the tackler foresees the carrier's next touch.

**The strongest knobs**

1. `check_SaftyRate_Last_Line` and `check_SaftyRate_No_Cover`: whether a defender with nobody behind him tackles at all.
2. `forecastHitRate`: whether he aims at the ball where it is, or where the carrier is about to push it.
3. `anime.pressTackleEnableAngleIdle` and `...Move`: from how far behind the carrier a tackle may start.
4. `anime.adjustLimitAngle...` and `anime.accelLimitSpeed...`: how far off a tackle can still reach the ball.

**Traps**

- The two safety rates **run from 0 to 1**. They are compared with a sine that never exceeds 1. Any value of 1 or more means the same: the last man, and
  a man without cover, **never** makes a standing tackle, unless he is pressing. A higher value is not "a bit safer".
- `forecastHitRate` runs from 0 to 1 too. At 1 or more nobody ever foresees a touch.
- The four `...AggressiveLv1` and `...Lv2` angles have no reader. The exe has its own: **135** degrees at level 1, **157.5** at level 2. Level 1 is a man of the
  playing style Destroyer, or any man while his team defends with its most aggressive setting; level 2 is both.
- `failAfterStopTime`, `check_SaftyRate_Delay`, `saftyRate_NearDist`, `saftyRate_FarDist`, `tackleThinkDisableToTrap`, `anime.playbackSpeed...` and
  `anime.shoulderSlideLimit` are changed in some patches and have no reader.
- `autoSideStepEnable` and `manualSideStepEnable` count only when `freeMoveTackleMode` is not 2. Stock is 2.

## The calculation

### Does he dare, `14096FDA0`

Asked each frame for every defender whom the reaction table lets try a tackle.

```
rest = sin(90 degrees * (1 - progress of the carrier's touch))      1 at the start of a touch and without one, 0 at its end
no tackle if  he is not ordered to press
         and  nobody covers him (no team-mate within 10 m in a sector of 60 degrees towards the goal)
         and  the last touch is older than 1/9 s
         and  rest < check_SaftyRate_No_Cover,      or, on the last line (less than 10 m from it),  rest < check_SaftyRate_Last_Line
```

In words: with the stock 0.4 and 0.5 a lonely defender only holds back in the last quarter to third of the carrier's touch, when the ball is about to be played past
him. At 1 and above he holds back always and only backs off.

### Where he aims, `1405BEBD0`, `14078EDF0`

```
the carrier will touch the ball before the tackle arrives   and   part of that touch already done > forecastHitRate
        ->  aim at the ball at that touch, up to 0.2 m on in the touch's direction   (up to 0.8 to 1.4 m once the motion runs)
else    ->  aim at the ball's present path
```

In words: a lower value lets the tackler read the dribble earlier; a high one lets him lunge at a ball that has just been pushed away.

### From which side, `1407902C0`

At the start of the motion:

```
limit = pressTackleEnableAngleIdle  (carrier slower than 11 km/h),  ...Move  (faster);   135 or 157.5 by level, see the traps
limit = limit - 0.4 * limit * near^2         near: 1 at 0.1 m from him, 0 from 1.5 m on
allowed if the angle between the carrier's front and the tackler is less than limit
     or, with ballVisibleCheck, if the ball lies less than 112.5 degrees off the tackler as seen from the carrier   (up to 135 with Ball Winning 95)
```

In words: 180 would be straight from behind. Very close to the carrier the allowed side shrinks by up to 40 percent.

The same two angles, divided by `enterSpeed` in place of 11, are also asked when a man chooses how to **dodge** another (`140737710`, `14073AA20`): an opponent
farther round than the limit is stepped around.

### How far it reaches, `14078D660`, `14078A640`, `140789F70`, `14078FB40`

```
bend of the motion at most   adjustLimitAngleIdle (slower than enterSpeed) or adjustLimitAngleMove          degrees
help towards the ball        accelLimitSpeedIdle or ...Move  +  clamp((Ball Winning - 40) / 59)^2           km/h
help backwards               accelBackLimitSpeed                                                            km/h
shoulder cutting in          shoulderInterruptSlideLimit + 0.1 * clamp((Ball Winning - 40) / 59)^2          m in all
```

In words: these values glide the tackler to the ball beyond what his legs do. High ones win more balls and look like skating.

### Which kinds, `14078E5A0`, `14078F290`

A set of allowed motions: the hold (`holdEnable`), the shoulder charge (`autoShoulder...`, separately for the computer's men and a human's, only while he runs), the
shoulder that cuts in between man and ball (`autoShoulderInterrupt...`), and for a pressing man the long-legged tackle (`stepMoveAutoTackleFarEnable`), the last only when the ball is
farther than 0.8 to 1.8 m from the carrier, less for aggressive men.

## Measured

12 matches with the length setting 5 (29703 to 48880 pictures each), each played twice, with the same teams and seed: once with `check_SaftyRate_Last_Line` 2.6 and `check_SaftyRate_No_Cover` 2.5 (installed), once with 0.5 and 0.4 (stock). Both sides together, a match:

| | 2.6 / 2.5 | 0.5 / 0.4 | difference, 95 percent range |
|---|---|---|---|
| tackles | 4.1 (spread 0.9) | 6.2 (3.0) | +2.1 +- 2.1 |
| tackles won | 1.7 (0.8) | 2.3 (1.7) | +0.6 +- 1.1 |
| interceptions | 4.3 (2.3) | 5.2 (2.2) | +0.9 +- 1.3 |
| fouls given | 1.0 (0.7) | 1.2 (1.0) | +0.2 +- 0.9 |
| goals | 1.4 (1.2) | 1.3 (1.1) | -0.2 +- 0.7 |

**Every one of these differences lies within the noise.** The tackles come close to a difference, no more. A second series with other seeds is to decide it.

## For the patch

Worked out from the code with the installed values. What it changes over a whole match is known only where this page says *measured*.

| installed | what the code makes of it | other values |
|---|---|---|
| `check_SaftyRate_Last_Line` 2.6, `check_SaftyRate_No_Cover` 2.5 | The scale ends at 1. The last man, and a man without cover, never makes a standing tackle of his own unless he is pressing. | 0.7 to 0.9 for "only when he is quite sure". |
| `forecastHitRate` 4.5 | The scale ends at 1 here too: no tackler foresees the carrier's next touch, not the best one. | 0.9 for "only the best"; 0.5 for smarter tacklers. |
| `anime.adjustLimitAngleIdle` 62.5, `...Move` 42.5 | A tackle bends three to four times as far after the ball: more of them hit. |  |
| `anime.ballVisibleCheck` on, `anime.pressTackleEnableAngle...` lower | Fewer from behind, but from any side where the ball lies open. |  |
| `anime.shoulderOnly` off, `shoulderInterruptSlideLimit` 0.5 | More cutting in with the shoulder, and it glides up to half a metre. |  |

12 more changed values have no reader, `check_SaftyRate_Delay` among them.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `anime.accelBackLimitSpeed` | f32, km/h | +0x40 | +0x8 | live | `140789F70` | Help backwards. Higher: he corrects a tackle that comes too far. |
| `anime.accelLimitSpeedIdle` | f32, km/h | +0x44 | +0xc | live | `14078A640` | Help towards the ball. Higher: reaches more, glides more. |
| `anime.accelLimitSpeedMove` | f32, km/h | +0x48 | +0x10 | live | `14078A640` | The same for tackles out of a run. 0 at stock: only Ball Winning helps, up to 1 km/h. |
| `anime.adjustLimitAngleIdle` | f32, degrees | +0x4c | +0x14 | live | `14078D660` | Bend of a tackle from a stand or a trot. 0 to 180. |
| `anime.adjustLimitAngleMove` | f32, degrees | +0x50 | +0x18 | live | `14078D660` | Bend of a tackle out of a run. |
| `anime.autoShoulderCom` | bool, switch | +0x54 | +0x1c | live | `14078E5A0` | The computer's men use the shoulder charge by themselves. |
| `anime.autoShoulderInterruptCom` | bool, switch | +0x55 | +0x1d | live | `14078E5A0` | The computer's men cut in with the shoulder. |
| `anime.autoShoulderInterruptUser` | bool, switch | +0x56 | +0x1e | live | `14078E5A0` | A human's men cut in with the shoulder. |
| `anime.autoShoulderUser` | bool, switch | +0x57 | +0x1f | live | `14078E5A0` | A human's men use the shoulder charge. |
| `anime.ballVisibleCheck` | bool, switch | +0x58 | +0x20 | live | `1407902C0` | On: he may also start where the ball is open to him, whatever the angle. More tackles from the side and behind. |
| `anime.enterSpeed` | f32, km/h | +0x5c | +0x24 | live | `140737710`, `14073AA20`, `14078D660`, `14078E470`, `14078F4F0` | Border between the standing and the running kinds of a tackle. |
| `anime.farCutFrame` | u32, frames | +0x60 | +0x28 | live | `14078D380`, `14078E470`, `14078FDB0` | Frames left out at the start of a far tackle. Higher: quicker, less run-up seen. |
| `anime.holdEnable` | bool, switch | +0x64 | +0x2c | live | `14078E5A0` | The hold with the arm. |
| `anime.midCutFrame` | u32, frames | +0x68 | +0x30 | live | `14078D380`, `14078E470`, `14078FDB0` | The same for a middle one. |
| `anime.nearCutFrame` | u32, frames | +0x6c | +0x34 | live | `14078D380`, `14078E470`, `14078FDB0` | The same for a near one. |
| `anime.playbackSpeedHighest` | f32 | +0x70 | +0x38 | no reader found | - | No reader found. |
| `anime.playbackSpeedLowest` | f32 | +0x74 | +0x3c | no reader found | - | as the row above |
| `anime.pressTackleEnableAngleIdleAggressiveLv1` | f32 | +0x7c | +0x44 | no reader found | - | No reader found. 135 and 157.5 in the exe. |
| `anime.pressTackleEnableAngleIdleAggressiveLv2` | f32 | +0x80 | +0x48 | no reader found | - | as the row above |
| `anime.pressTackleEnableAngleMoveAggressiveLv1` | f32 | +0x88 | +0x50 | no reader found | - | as the row above |
| `anime.pressTackleEnableAngleMoveAggressiveLv2` | f32 | +0x8c | +0x54 | no reader found | - | as the row above |
| `anime.pressTackleEnableAngleIdle` | f32, degrees | +0x78 | +0x40 | live | `140737710`, `14073AA20`, `1407902C0` | Largest angle off the front of a slow carrier. Higher: more from behind, more fouls. |
| `anime.pressTackleEnableAngleMove` | f32, degrees | +0x84 | +0x4c | live | `140737710`, `14073AA20`, `1407902C0` | The same for a running carrier. |
| `anime.shoulderCutFrame` | u32, frames | +0x90 | +0x58 | live | `14078FDB0` | Frames left out at the start of a shoulder charge. |
| `anime.shoulderInterruptSlideLimit` | f32, m | +0x94 | +0x5c | live | `14078FB40` | How far the shoulder that cuts in may glide. |
| `anime.shoulderOnly` | bool, switch | +0x98 | +0x60 | live | `14078E5A0` | On: no cutting in with the shoulder on one kind of order. Off: more. |
| `anime.shoulderSlideLimit` | f32 | +0x9c | +0x64 | no reader found | - | No reader found. |
| `anime.stepMoveAutoTackleFarEnable` | bool, switch | +0xa0 | +0x68 | live | `14078F290` | The long-legged tackle of a pressing man. |
| `autoSideStepEnable` | bool, switch | +0x4 | +0x6c | read, no effect at stock | `140970E40` | Only when `freeMoveTackleMode` is not 2. Off: a human's man who steps sideways does not tackle by himself. |
| `check_SaftyRate_Delay` | f32 | +0x8 | +0x70 | no reader found | - | No reader found. |
| `check_SaftyRate_Last_Line` | f32, 0 to 1 | +0xc | +0x74 | live | `14096FDA0` | See above. 0: the last man tackles freely. 1 and more: never. |
| `check_SaftyRate_No_Cover` | f32, 0 to 1 | +0x10 | +0x78 | live | `14096FDA0` | The same for a man without cover. |
| `failAfterStopTime` | f32 | +0x14 | +0x7c | no reader found | - | No reader found. |
| `forecastHitRate` | f32, 0 to 1 | +0x18 | +0x80 | live | `1405BEBD0`, `14078EDF0` | See above. 0: always foresees. 1 and more: never. |
| `freeMoveTackleMode` | u32, 0, 1, 2 | +0x1c | +0x84 | live | `140970E40`, `1409F9600` | 2: no extra rule. Else the two side step switches count; 1 also lets a very slow ball be taken in place of being tackled (`1409F9600`). |
| `manualSideStepEnable` | bool, switch | +0x20 | +0x88 | read, no effect at stock | `140970E40` | As `autoSideStepEnable`, while he steps by order. |
| `reactionStartFrame` | u32 | +0x24 | +0x8c | no reader found | - | No reader found. |
| `saftyRate_FarDist` | f32 | +0x28 | +0x90 | no reader found | - | No reader found. |
| `saftyRate_NearDist` | f32 | +0x2c | +0x94 | no reader found | - | as the row above |
| `tackleThinkDisableToTrap` | f32 | +0x30 | +0x98 | no reader found | - | No reader found. |

## Worth measuring

`check_SaftyRate_Last_Line` and `..._No_Cover` 2.6 and 2.5 against 0.5 and 0.4 (standing tackles and shots per match), and against 1.0 and 1.0: the code says the same
match. `forecastHitRate` 4.5 against 0.5 (share of tackles won).
