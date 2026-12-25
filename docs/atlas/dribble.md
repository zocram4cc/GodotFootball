# dribble.o (constant_player.bin)

**What it governs.** Switches of the close dribble: how sharp a turn one touch may bring at a sprint, how early a touch can be broken off, the slow
dribble, and the stumble past a near opponent. Not the speed of the dribble and not the length of the touches: those have no field here.

**The strongest knobs**

1. The three `dribbleAngleLimit...`: the sharpest turn of a touch into a sprint.
2. `hitBeforeCancelStraightTest`: how late a man may still change his mind before the touch.
3. `cancelFrameTest`: how soon the next touch may follow the last.
4. `slowDribble.enable` with `stickRate`: whether a half pushed stick means a slow dribble.
5. `staggerDribble.enemyDist`: how near an opponent must be for the ball carrier to be put off his stride.

**Traps**

- The angle limits **end at 112.5 degrees**. The code cuts only turns above the limit and below 112.5; sharper turns are never cut. So any limit of 112.5 or more
  switches the cut off, and 120 or 190 are the same. And at the stock 45 a turn of 100 degrees becomes 45, while one of 120 stays 120.
- The limits hold only when the touch leads into a **sprint**. At a run or a jog there is none.
- `dribbleStopDist`, `dribbleStopSpeed` and `dribbleFrontNormalTouchRate` are changed in some patches and have no reader.
- `slowDribble.stickRate` 1 with `stickKeepTime` 0 means: everything short of a stick fully pushed is a slow dribble, at once.

## The calculation

### Turn into a sprint, `1407BB400`

Asked by the choice of the next touch (`1407A4D30`), only when the wanted speed is the sprint.

```
limit = StopToDash from a stand or one more state,  RunToDash from a run,  Dash within a sprint
turn  = wanted direction - present direction;     if limit < |turn| < 112.5:   turn = limit, to the same side
```

In words: a sprinting man can bend his run by so much per touch and needs several touches for more, unless he turns back altogether.

### How early and how late a touch can be broken off, `1407B05F0`, `1407F9FC0`

Every frame of the dribble motion.

```
after a touch:   cancelFrameTest on:  the next one not before 0.425, 0.45, 0.5 or 0.75 s, by the motion
                 off:                 as the motion's own data say
                 cancelAfterRotation: and not before the motion has finished turning
before a touch:  a change is possible until n/60 s before the ball is hit,  n = 8 to 18 by direction (table in the exe)
                 hitBeforeCancelStraightTest on:  n = 8 for all directions but the one straight back
                 hitBeforeCancelTest on:          n = 8 for all
```

In words: with the stock table a man is committed to his touch up to 0.3 s before it; with 8 only 0.13 s. The dribble answers the stick more
quickly, for the computer's men as well.

### The slow dribble, `1408B6460`

A human's, each frame:

```
stick < stickRate   for stickKeepTime seconds   and the sprint button not held   ->  the slow dribble;  jogEnable: at a jog
but not while the stick is just let go after having been fully pushed, for a man already dribbling
```

In words: half a stick makes him slow down with the ball at his feet.

`neutralEnable` (`1407B2D60`, `1407CC760`, `1407CFE80`): with no stick at all he goes on to a point 5 m ahead, and is drawn towards the ball's own speed by 5 percent
a step. `neutralEnable2` (`140519550`): with no stick and more than 5 km/h he keeps jogging at 11 km/h in his direction in place of stopping.

### Off his stride, `1407AD150`

At the choice of a touch:

```
reach = (1 - 0.3 * PC^2) * staggerDribble.enemyDist + 0.3 * (1 just after a contact, gone after 0.13 s)      m
PC    = clamp((Physical Contact - 40) / 60)
an opponent within reach  ->  a motion of the stumbling kind is tried
```

In words: an opponent this near makes the carrier stumble; a strong man allows him up to 30 percent nearer.

## For the patch

Worked out from the code with the installed values. What it changes over a whole match is known only where this page says *measured*.

| installed | what the code makes of it | other values |
|---|---|---|
| `dribbleAngleLimitDash` 120, `...RunToDash` 190, `...StopToDash` 190 | No limit any more: from 112.5 degrees on every turn of a sprint is allowed. A sprinting carrier may touch the ball even straight back. | For sharp but not free turns 67.5 to 90. |
| `slowDribble.enable`, `.neutralEnable`, `.neutralEnable2` on | A human's man with the stick half pushed dribbles slowly, and goes on jogging when it is let go. |  |
| `slowDribble.stickKeepTime` 1.4e-45 | This is the whole number 1 written into a place for a decimal number; read as seconds it is 0. The slow dribble begins at once. | 1.0 as a decimal number is one second, 0.1 to 0.2 a short delay. |
| `staggerDribble.enemyDist` 1.29 | Opponents make a carrier stumble from half a metre farther away. |  |

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `adjustAngleFlag` | bool, switch | +0x0 | +0x8 | live | `1407A3A30`, `1407B05F0` | On: during the touch the direction is corrected towards the ball, and away from an opponent to the side (`1407A3A30`). Off: the motion keeps its direction. |
| `burstTest` | bool, switch | +0x1 | +0x9 | live | `1407D8290` | On: the big touch past a man is always the one straight kind. Off: its side is chosen by where the nearest opponent stands (`1407D8290`). |
| `cancelAfterRotation` | bool, switch | +0x2 | +0xa | live | `1407B05F0` | On: no next touch before the turn of the last one is finished. Heavier dribble. |
| `cancelFrameTest` | bool, switch | +0x3 | +0xb | live | `1407B05F0` | On: the times in the exe are the least between touches. Off: only the motion's own. |
| `dribbleAngleLimitDash` | f32, degrees | +0x4 | +0xc | live | `1407BB400` | Sharpest turn of a touch within a sprint. From 112.5 on: no limit. |
| `dribbleAngleLimitRunToDash` | f32, degrees | +0x8 | +0x10 | live | `1407BB400` | The same from a run into a sprint. |
| `dribbleAngleLimitStopToDash` | f32, degrees | +0xc | +0x14 | live | `1407BB400` | The same from a stand into a sprint. |
| `dribbleFrontNormalTouchEnable` | bool | +0x10 | +0x18 | no reader found | - | No reader found. |
| `dribbleFrontNormalTouchRate` | f32 | +0x14 | +0x1c | no reader found | - | as the row above |
| `dribbleGotoAddFrame` | u32 | +0x18 | +0x20 | no reader found | - | No reader found. |
| `dribbleStopDetailCheck` | bool | +0x1c | +0x24 | no reader found | - | No reader found. |
| `dribbleStopDist` | f32 | +0x20 | +0x28 | no reader found | - | as the row above |
| `dribbleStopSpeed` | f32 | +0x24 | +0x2c | no reader found | - | as the row above |
| `fakeDribble.enable` | bool, switch | +0x40 | +0x30 | live | `1407AA4E0` | On: with less than 0.31 s to the next touch a turn may get a dummy step (`1407AA4E0`). Off: never. |
| `hitBeforeCancelStraightTest` | bool, switch | +0x2c | +0x31 | live | `1407F9FC0` | On: a change is possible until 8/60 s before the touch in all directions but straight back. |
| `hitBeforeCancelTest` | bool, switch | +0x2d | +0x32 | live | `1407F9FC0` | On: the same without the exception. Wins over the other. |
| `slowDribble.enable` | bool, switch | +0x50 | +0x34 | live | `1408B6460` | On: half a stick is a slow dribble. Human players only. |
| `slowDribble.jogEnable` | bool, switch | +0x51 | +0x35 | live | `1408B6460` | On: the slow dribble is a jog. Off: slower still, the careful kind. |
| `slowDribble.neutralEnable` | bool, switch | +0x52 | +0x36 | live | `1407B2D60`, `1407CC760`, `1407CFE80` | On: without a stick the dribble rolls on. |
| `slowDribble.neutralEnable2` | bool, switch | +0x53 | +0x37 | live | `140519550` | On: without a stick he keeps jogging. |
| `slowDribble.stickKeepTime` | f32, s | +0x54 | +0x38 | live | `1408B6460` | How long the stick must be held short. 0: at once. |
| `slowDribble.stickRate` | f32, 0 to 1 | +0x58 | +0x3c | live | `1408B6460` | Below this much stick the slow dribble begins. Needs `enable`. |
| `staggerDribble.debugAlways` | bool, switch | +0x60 | +0x40 | live | `1407AD150` | On: every touch tries to stumble. For tests. |
| `staggerDribble.enable` | bool, switch | +0x61 | +0x41 | live | `1407AD150` | Off: opponents near by never put the carrier off his stride in this way. |
| `staggerDribble.enemyDist` | f32, m | +0x64 | +0x44 | live | `1407AD150` | How near an opponent must be. Higher: carriers stumble more in traffic, weak ones most. |

## Worth measuring

`staggerDribble.enemyDist` 1.29 against 3 (balls lost per match). `dribbleAngleLimitDash` 120 against 190: the code says the same match.
