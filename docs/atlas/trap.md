# trap.o (constant_player.bin)

**What it governs.** Receiving: how soon a man may touch a ball after somebody else did, how far in front of himself his first
touch puts it, how clean the touch is, and when he is free to do the next thing.

**The strongest knobs**

1. `touchAfterSec.*`: the wait after the last touch before a man may trap at all. This is where interceptions and rebounds are
   made easy or hard.
2. `ballForceDirect.blendStartFrame.offsetPos_*`: how many metres ahead the first touch leaves the ball.
3. `ballControlRate`: scales every man's control. Below 1 all touches get heavier.
4. `reactionTrapBall.checkTime`: 0 in the file; anything above it is a reaction time for every trap of every man.
5. `busyTrapControl.*`: whether a man may turn with the ball just after an opponent has played it.

**Traps**

- Twenty-four of the 120 fields have no reader we could find: all nine `ballForceDirect.cancelFrame.*` with their switch, the three
  `autoR2.*`, `trapLoss`, `trapLossDashOnly`, `trapChapeuAuto`, `rateCollisionSpin`, `ballForceDirect.use`, `defenseTrap.custom.*`,
  `defenseTrap.checkDistKeepPlayerToBall`, `reachOut.ballSpeed`, `reachOut.reach`. Tuning them does nothing.
- `reachOut`: only the switch is read. The speed from which a man may stretch for the ball is 40 km/h in the exe, not the 50
  of the file.
- `ballForceDirect.blendStartFrame.*` are not frames but metres. The time is `blendStartAfterFrame`.
- `runDashSetting` and `burstSetting` multiply and then clamp. As long as min equals max, or the product stays below min, the
  ratio and max do nothing: the result is min. A file value of 1.25 * 1.2 = 1.5 is lifted to a min of 2.25 whatever max says.
- `reactionTrapBall.reaction*` does not delay trapping in general. It only forbids a list of about 70 quick trap motions until
  the time is over. A man with other motions in reach still traps.
- `stopTrap`, `animeBlend`, `animeCancelFrame` and `ballInAngle` have a `use` switch that is off at stock. Their other values wait
  for it.

## When may he trap

Seen in code, `1409FA720`, asked by the trap action of every man on the pitch each time he thinks (`1409FA520`), human or
computer. `BW` is `clamp((Ball Winning - 40) / 59)`. The ball's last event has a kind: 1 short kick, 2 high kick, 3 and 16 other
passes, 5 shot, 7 touch.

```
the ball belongs to me                       wait = offence
the ball belongs to somebody else            wait = defenceKeep
the ball is free, a team-mate passed it      wait = offence
the ball is free, anything else              wait = defence + 0.1 * (1 - BW^2)
the last event was a shot                    wait = shoot + 0.1 * (1 - BW^2)            (ball up to 80 km/h)
                                             wait = shootSpeedBall + 0.1 * (1 - BW^2)   (faster)
I passed it myself                           wait * 3
I touched it before the last event, not long ago      wait * 2
trap refused while   now - time of the last event < wait
```

In words: after every touch by somebody else a man has to let a short time pass before he may take the ball; who touched it and how
choose the time, and good ball winners get up to a tenth of a second off.

The `0.1`, the exponent and the `* 3` are in the exe. So Ball Winning 99 saves a tenth of a second and Ball Winning 80 already
half of it. When the ball belongs to an opponent, `1409F9600` (see `defenseTrap`) and `140971450` refuse on their own grounds
first: he shields it, he is about to touch it, the angle between us is wrong. No value here overrules that.

## How the touch goes

Seen in code, `14085E3C0`. The target point is `offsetPos` metres from the foot along the way he wants to go, scaled with his
body size. A search over the flight of the ball finds the speed that brings it there `blendStartAfterFrame` after the touch.
Then `1408614C0` spoils it:

```
q     = clamp((control - limit - 40) / 59) * ballControlRate
control = mean of Ball Control as it is now and as it is in the data
limit = (1 - weak foot accuracy) * ballControlWeekFootDownLimit      only with the weaker foot
angle error  = +- (5, or 10 for a ball in the air) + up to 10 (15) more when the ball comes faster than 15 + 20 * q^2 km/h
bounce       = energy of the ball against the body, less with higher q, partly turned upwards
speed error  = random * (1 - q) * ...
```

In words: the better his control, the closer the ball goes to where he wants it. A hard ball turns away and jumps up more, a ball in
the air more still, and with the wrong foot he counts as a poorer man.

The 5, 10, 15, 20 and the shape of the bounce are in the exe. `offsetPos` is where he *wants* the ball, `ballControlRate` how
close he gets.

Fixed additions: many trap motions carry their own correction of the target, -1.7 to +1.0 m (`140855230`).

## For the patch

Worked out from the code with the installed values. What it changes over a whole match is known only where this page says *measured*.

| installed | what the code makes of it | other values |
|---|---|---|
| `touchAfterSec.offence` 0.05 | Team-mates may take a pass a tenth of a second sooner: one-touch play at close range works. |  |
| `touchAfterSec.shoot` 0.5, `.shootSpeedBall` 0.75 | Defenders do not touch a shot for half a second and more: more shots get through, fewer lucky blocks. |  |
| `reactionTrapBall.reaction...` 0.05 to 0.13 | Quick trapping motions are free almost at once, for poor and good men alike; the gap between them is gone. | For a gap: high values for `paraMin`, low ones for `paraMax`. |
| `offsetPos_...` a quarter of a metre less | The first touch stays closer to the foot. |  |

9 more changed values have no reader or wait for a switch that is off.

## Fields

`60ths` is frames of 1/60 s; PES converts them to its own 54 steps per second. "Idle, Run, Dash" is how he moves before the
touch and how he wants to move after it.

### When a man may touch the ball

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `touchAfterSec.offence` | f32, s | +0x3c8 | +0x1bc | live | `1409FA720` | Wait after the pass of a team-mate, and for the man who has the ball. Lower: one-touch football, passes at close range are taken. Higher: receivers let balls run past. |
| `touchAfterSec.defence` | f32, s | +0x3c0 | +0x1b4 | live | `1409FA720` | Wait for a free ball the other side played, plus 0.1 s for poor Ball Winning. Higher: passes slip through defenders, dribblers get away with loose touches. Lower: every pass near a defender is cut out. |
| `touchAfterSec.defenceKeep` | f32, s | +0x3c4 | +0x1b8 | live | `140971450`, `1409FA720` | Wait for the ball another man owns; also read by the tackle side (`140971450`), which lets a defender step in once it is over. Lower: the ball is picked off a dribbler's foot at once. |
| `touchAfterSec.shoot` | f32, s | +0x3cc | +0x1c0 | live | `1409FA720` | Wait after a shot up to 80 km/h, for everybody except the keeper's own catching. Higher: shots go through bodies that cannot react; blocks are a different object (`block.o`). |
| `touchAfterSec.shootSpeedBall` | f32, s | +0x3d0 | +0x1c4 | live | `1409FA720` | The same after a shot above 80 km/h. |
| `reactionTrapBall.use` | bool | +0x3a4 | +0x1a0 | live | `14079D830`, `1408481B0`, `140857010` | Switch of the whole group. |
| `reactionTrapBall.checkTime` | f32, s | +0x390 | +0x12c | live | `1408481B0` | Every trap is refused until this time after the last event, for every man. 0 = off. The bluntest reaction knob there is. |
| `reactionTrapBall.reactionIK` | bool | +0x39c | +0x178 | live | `14079D830` | Off: the foot no longer reaches for the ball by inverse kinematics on reaction traps. Looks, not play. |
| `reactionTrapBall.reactionOwnBall.use` | bool | +0x388 | +0x19c | live | `140857010` | Whether the times below hold for balls of the own side. |
| `reactionTrapBall.reactionEnemyBall.use` | bool | +0x318 | +0x174 | live | `140857010` | Whether they hold for balls of the other side. |
| `reactionTrapBall.reactionBoundBall.use` | bool | +0x2a8 | +0x150 | live | `140857010` | Whether they hold for rebounds; checked before the other two. |
| `reactionTrapBall.reactionBoundBall.airBall.paraMin.reactionBallSpeed` | f32, km/h | +0x250 | +0x138 | live | `140846610` | Ball speed from which the reaction time is asked at all, for a man with Ball Control 40. Slower balls: no wait. `groundBall` is a ball lower than a fixed share of his height, `airBall` one above it. |
| `reactionTrapBall.reactionBoundBall.groundBall.paraMin.reactionBallSpeed` | f32, km/h | +0x280 | +0x148 | live | `140846610` | as the row above |
| `reactionTrapBall.reactionEnemyBall.airBall.paraMin.reactionBallSpeed` | f32, km/h | +0x2c0 | +0x15c | live | `140846610` | as the row above |
| `reactionTrapBall.reactionEnemyBall.groundBall.paraMin.reactionBallSpeed` | f32, km/h | +0x2f0 | +0x16c | live | `140846610` | as the row above |
| `reactionTrapBall.reactionOwnBall.airBall.paraMin.reactionBallSpeed` | f32, km/h | +0x330 | +0x184 | live | `140846610` | as the row above |
| `reactionTrapBall.reactionOwnBall.groundBall.paraMin.reactionBallSpeed` | f32, km/h | +0x360 | +0x194 | live | `140846610` | as the row above |
| `reactionTrapBall.reactionBoundBall.airBall.paraMax.reactionBallSpeed` | f32, km/h | +0x240 | +0x130 | live | `140846610` | The same for Ball Control 99; in between a straight line. Above paraMin: good men need no reaction time up to faster balls. |
| `reactionTrapBall.reactionBoundBall.groundBall.paraMax.reactionBallSpeed` | f32, km/h | +0x270 | +0x140 | live | `140846610` | as the row above |
| `reactionTrapBall.reactionEnemyBall.airBall.paraMax.reactionBallSpeed` | f32, km/h | +0x2b0 | +0x154 | live | `140846610` | as the row above |
| `reactionTrapBall.reactionEnemyBall.groundBall.paraMax.reactionBallSpeed` | f32, km/h | +0x2e0 | +0x164 | live | `140846610` | as the row above |
| `reactionTrapBall.reactionOwnBall.airBall.paraMax.reactionBallSpeed` | f32, km/h | +0x320 | +0x17c | live | `140846610` | as the row above |
| `reactionTrapBall.reactionOwnBall.groundBall.paraMax.reactionBallSpeed` | f32, km/h | +0x350 | +0x18c | live | `140846610` | as the row above |
| `reactionTrapBall.reactionBoundBall.airBall.paraMin.reactionTime` | f32, s | +0x254 | +0x13c | live | `140846610` | Reaction time of a man with Ball Control 40. Until it is over the quick trap motions are barred. Higher: poor men take fast balls only with the plain motions, or not. |
| `reactionTrapBall.reactionBoundBall.groundBall.paraMin.reactionTime` | f32, s | +0x284 | +0x14c | live | `140846610` | as the row above |
| `reactionTrapBall.reactionEnemyBall.airBall.paraMin.reactionTime` | f32, s | +0x2c4 | +0x160 | live | `140846610` | as the row above |
| `reactionTrapBall.reactionEnemyBall.groundBall.paraMin.reactionTime` | f32, s | +0x2f4 | +0x170 | live | `140846610` | as the row above |
| `reactionTrapBall.reactionOwnBall.airBall.paraMin.reactionTime` | f32, s | +0x334 | +0x188 | live | `140846610` | as the row above |
| `reactionTrapBall.reactionOwnBall.groundBall.paraMin.reactionTime` | f32, s | +0x364 | +0x198 | live | `140846610` | as the row above |
| `reactionTrapBall.reactionBoundBall.airBall.paraMax.reactionTime` | f32, s | +0x244 | +0x134 | live | `140846610` | The same for Ball Control 99. |
| `reactionTrapBall.reactionBoundBall.groundBall.paraMax.reactionTime` | f32, s | +0x274 | +0x144 | live | `140846610` | as the row above |
| `reactionTrapBall.reactionEnemyBall.airBall.paraMax.reactionTime` | f32, s | +0x2b4 | +0x158 | live | `140846610` | as the row above |
| `reactionTrapBall.reactionEnemyBall.groundBall.paraMax.reactionTime` | f32, s | +0x2e4 | +0x168 | live | `140846610` | as the row above |
| `reactionTrapBall.reactionOwnBall.airBall.paraMax.reactionTime` | f32, s | +0x324 | +0x180 | live | `140846610` | as the row above |
| `reactionTrapBall.reactionOwnBall.groundBall.paraMax.reactionTime` | f32, s | +0x354 | +0x190 | live | `140846610` | as the row above |

### Where the first touch goes

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `ballForceDirect.blendStartAfterFrame` | u32, 60ths | +0x160 | +0x40 | live | `140862370` | How long after the touch the ball should be at the target point. With the same offset, higher means a softer, slower touch; lower a harder one. |
| `ballForceDirect.blendStartFrame.offsetPos_Idle_Idle` | f32, m | +0xc0 | +0x54 | live | `140855D70` | Distance of that point when he stands and wants to stay. Higher: the ball springs off him. |
| `ballForceDirect.blendStartFrame.offsetPos_Idle_Run` | f32, m | +0xc4 | +0x58 | live | `140855D70` | From standing into a run. With the dash button held it goes through `runDashSetting`; with a burst through `burstSetting`. After a jump-band trap the exe adds 0.25. |
| `ballForceDirect.blendStartFrame.offsetPos_Idle_Dash` | f32, m | +0xbc | +0x50 | live | `140855D70` | From standing into a sprint. |
| `ballForceDirect.blendStartFrame.offsetPos_Run_Idle` | f32, m | +0xc8 | +0x5c | live | `140855D70` | Stopping out of a run. |
| `ballForceDirect.blendStartFrame.offsetPos_Run_Run` | f32, m | +0xcc | +0x60 | live | `140855D70` | The common trap on the move. |
| `ballForceDirect.blendStartFrame.offsetPos_Run_dash` | f32, m | +0xd0 | +0x64 | live | `140855D70` | Out of a run into a sprint: how far he knocks it past his man. |
| `ballForceDirect.blendStartFrame.offsetPos_Dash_Idle` | f32, m | +0xb4 | +0x48 | live | `140855D70` | Stopping out of a sprint. |
| `ballForceDirect.blendStartFrame.offsetPos_Dash_Run` | f32, m | +0xb8 | +0x4c | live | `140855D70` | Slowing out of a sprint. |
| `ballForceDirect.blendStartFrame.offsetPos_Dash_Dash` | f32, m | +0xb0 | +0x44 | live | `140855D70` | Sprint to sprint. Higher: faster breaks, more balls for the keeper. |
| `ballForceDirect.runDashSetting.ratio` | f32, factor | +0x158 | +0xcc | live | `140855D70` | With the dash button and a target "Run": offset * ratio, then clamped to min and max. Only visible if the product lies between them. |
| `ballForceDirect.runDashSetting.min` | f32, m | +0x154 | +0xc8 | live | `140855D70` | Lowest result. At stock equal to max, so it alone sets the dashing trap. |
| `ballForceDirect.runDashSetting.max` | f32, m | +0x150 | +0xc4 | live | `140855D70` | Highest result. |
| `ballForceDirect.burstSetting.ratio` | f32, factor | +0x108 | +0x88 | live | `140855D70` | The same for the burst (double dash) touch, applied after `runDashSetting`. |
| `ballForceDirect.burstSetting.min` | f32, m | +0x104 | +0x84 | live | `140855D70` | Lowest result; at stock equal to max. |
| `ballForceDirect.burstSetting.max` | f32, m | +0x100 | +0x80 | live | `140855D70` | Highest result. |
| `ballForceDirect.kickBasis.offsetPos_Idle` | f32, m | +0x144 | +0xb8 | live | `14084BBD0` | Distance used instead when a kick is already waiting: how the ball is laid up for the pass or shot, standing. |
| `ballForceDirect.kickBasis.offsetPos_Run` | f32, m | +0x148 | +0xbc | live | `14084BBD0` | The same, running. Higher: he has to run after his own lay-up. |
| `ballForceDirect.kickBasis.offsetPos_Dash` | f32, m | +0x140 | +0xb4 | live | `14084BBD0` | The same, sprinting. |
| `ballForceDirect.blendStartSpeed.use` | bool | +0xf4 | +0x7c | read, switched off | `140855D70` | On: the nine offsets above are replaced by the speed rule below. |
| `ballForceDirect.blendStartSpeed.speed_0` | f32, m | +0xe8 | +0x70 | read, switched off | `1408568F0` | Offset at speed 0. (The rule is called with speed 0 always, so only this one of the three can ever matter: `140855D70` passes the constant 0.) |
| `ballForceDirect.blendStartSpeed.speed_15` | f32, m | +0xec | +0x74 | read, switched off | `1408568F0` | Offset at 15 km/h. Never reached, see above. |
| `ballForceDirect.blendStartSpeed.speed_28` | f32, m | +0xf0 | +0x78 | read, switched off | `1408568F0` | Offset at 28 km/h. Never reached, see above. |
| `ballForceDirect.blendStartSpeed.dashOfRun` | f32, m | +0xe4 | +0x6c | read, switched off | `140855D70` | Added with the dash button when the target is "Run". |
| `ballForceDirect.blendStartSpeed.burst` | f32, m | +0xe0 | +0x68 | read, switched off | `140855D70` | Added on a burst. |
| `ballForceDirect.cancelFrameOffsetPos` | bool | +0x174 | +0xb0 | no reader found | - | No reader found. |
| `ballForceDirect.cancelFrame.offsetPos_Dash_Dash` | f32 | +0x110 | +0x8c | no reader found | - | No reader found. |
| `ballForceDirect.cancelFrame.offsetPos_Dash_Idle` | f32 | +0x114 | +0x90 | no reader found | - | as the row above |
| `ballForceDirect.cancelFrame.offsetPos_Dash_Run` | f32 | +0x118 | +0x94 | no reader found | - | as the row above |
| `ballForceDirect.cancelFrame.offsetPos_Idle_Dash` | f32 | +0x11c | +0x98 | no reader found | - | as the row above |
| `ballForceDirect.cancelFrame.offsetPos_Idle_Idle` | f32 | +0x120 | +0x9c | no reader found | - | as the row above |
| `ballForceDirect.cancelFrame.offsetPos_Idle_Run` | f32 | +0x124 | +0xa0 | no reader found | - | as the row above |
| `ballForceDirect.cancelFrame.offsetPos_Run_Idle` | f32 | +0x128 | +0xa4 | no reader found | - | as the row above |
| `ballForceDirect.cancelFrame.offsetPos_Run_Run` | f32 | +0x12c | +0xa8 | no reader found | - | as the row above |
| `ballForceDirect.cancelFrame.offsetPos_Run_dash` | f32 | +0x130 | +0xac | no reader found | - | as the row above |
| `ballForceDirect.rateCollisionSpin` | f32 | +0x17c | +0xc0 | no reader found | - | No reader found. |
| `ballForceDirect.use` | bool | +0x184 | +0xd0 | no reader found | - | No reader found; the direct method is always on. |

### How clean the touch is

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `ballControlRate` | f32, factor | +0x10 | +0x38 | live | `140862530` | Multiplies the control quality `q` of every man after the clamp. 0.8: the best man traps like Ball Control 87. Above 1 the error terms `(1 - q)` turn negative for good men, so 1 is the sensible ceiling. |
| `ballControlWeekFootDownLimit` | f32, points | +0x14 | +0x3c | live | `140862530` | Taken off Ball Control with the weaker foot: all of it at weak foot accuracy 1, nothing at the highest. Higher: men turn onto their good foot or lose the ball. |
| `staggerTrapHeight` | f32, m | +0x38 | +0x1a4 | live | `14079A470` | Highest ball a stumbling or falling man can still take. On his feet the limit is 3 m, in the exe. |
| `reachOut.use` | bool | +0x238 | +0x128 | live | `14085F240` | Off: no second try with a stretched leg when no normal trap reaches a ball faster than 40 km/h. |
| `reachOut.ballSpeed` | f32 | +0x230 | +0x120 | no reader found | - | No reader found; `14085F240` has 40 km/h written in. |
| `reachOut.reach` | f32 | +0x234 | +0x124 | no reader found | - | No reader found. |
| `ballInAngle.use` | bool | +0x191 | +0xd5 | read, switched off | `140857840` | On: a trap motion is only allowed when the ball comes within 30 degrees of the direction it was made for. Off: any direction, so men take balls with motions that do not fit. |
| `ballInAngle.angleOpen` | bool | +0x190 | +0xd4 | live | `140846800` | Widens the window of directions for the turning and side-foot trap motions (at least 45 degrees to the near side, 135 or 180 to the far side). Off: only the window of the motion itself; fewer turns on the first touch. |

### Taking the ball off an opponent by trapping it

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `defenseTrap.use` | bool | +0x204 | +0x10c | live | `1409F9600` | On: the rules below decide whether a defender may simply control the ball at an opponent's feet. Off: an older rule that refuses more by angles. |
| `defenseTrap.checkBallHeight` | f32, m | +0x1f0 | +0xf0 | live | `1409F9600` | He may not, while the ball is lower than this **and** farther from him than checkBallLimitRange **and** rises or falls slower than checkBallMoveVecY **and** the opponent will be within 1.5 m of it. Lower: defenders nick low balls more often. |
| `defenseTrap.checkBallLimitRange` | f32, m | +0x1f4 | +0xf4 | live | `1409F9600` | The ball must be this close to him before the refusal is lifted. Higher: easier for the defender. |
| `defenseTrap.checkBallMoveVecY` | f32, km/h | +0x1f8 | +0xf8 | live | `1409F9600` | Vertical speed above which the ball counts as loose. Lower: any bounce frees it. |
| `defenseTrap.checkDistKeepPlayerToBall` | f32 | +0x1fc | +0xfc | no reader found | - | No reader found. The 1.75 m is in the exe (`140971450`), and grows by up to 1 m when the two men face each other. |
| `defenseTrap.custom.angleOut` | f32 | +0x1e0 | +0x100 | no reader found | - | No reader found. |
| `defenseTrap.custom.speedOut` | u32 | +0x1e4 | +0x104 | no reader found | - | as the row above |
| `defenseTrap.custom.use` | bool | +0x1e8 | +0x108 | no reader found | - | as the row above |

### Under pressure

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `busyTrapControl.use` | bool | +0x1b0 | +0xe8 | live | `1409FBCE0` | Switch of the group (`1409FBCE0`). |
| `busyTrapControl.busyTime` | f32, s | +0x1a0 | +0xd8 | live | `1409FBCE0` | For so long after the last event by somebody else, on a ball faster than 13.5 km/h, the direction of the first touch is limited. Higher: interceptors stop the ball dead for longer instead of turning away with it. |
| `busyTrapControl.stopTrapStopTurnAngle` | f32, deg | +0x1ac | +0xe4 | live | `1409FBCE0` | Turn from which a slow or standing man must stop the ball. At -1 every turn is too much, so he always stops it. Raise it to let him turn. |
| `busyTrapControl.runTrapStopTurnAngle` | f32, deg | +0x1a8 | +0xe0 | live | `1409FBCE0` | The same for a man running fast in the direction he faces. |
| `busyTrapControl.checkMyBallPass` | bool | +0x1a4 | +0xdc | live | `1409FBCE0` | Off: passes of the own side are free of all this. On: the limits hold for them too. |

### What he may do next

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `hitAfterCancel.hitAfterCancelFrameLimit` | u32, 60ths | +0x224 | +0x114 | live | `140798390` | Latest moment after the touch at which a trap gives way to the next action. |
| `hitAfterCancel.frameRange` | u32, 60ths | +0x220 | +0x110 | live | `140798390` | Extra wait for poor control: `wait = own end of the motion + frameRange * (1 - q)`, `q = clamp((Ball Control - min) / (max - min))`, never past the limit above. In words: the poorer his control, the longer he is tied to the trap. Higher: the gap between good and poor men in quickness after the touch grows. |
| `hitAfterCancel.parameterRange.min` | u32, Ball Control | +0x214 | +0x11c | live | `140798390` | Up to here the full extra wait. |
| `hitAfterCancel.parameterRange.max` | u32, Ball Control | +0x210 | +0x118 | live | `140798390` | From here none. |
| `cancel.hitBefore.jumpStartFrame` | u32, 60ths | +0x1c0 | +0xec | live | `1407995D0` | In jumping traps, how long after the take-off begins he can still break off into another action. |
| `animeCancelFrame.use` | bool | +0x9c | +0x28 | read, switched off | `1407995D0` | On: the two times below are added to the moment a trap may be left. |
| `animeCancelFrame.hitFrameBase` | bool | +0x90 | +0x1c | read, switched off | `1407995D0` | On: counted from the touch; off: added to the normal moment. |
| `animeCancelFrame.kickAddTime` | f32, s | +0x94 | +0x20 | read, switched off | `1407995D0` | For leaving into a pass or shot. |
| `animeCancelFrame.otherAddTime` | f32, s | +0x98 | +0x24 | read, switched off | `1407995D0` | For leaving into anything else. |
| `trapCutFrame.default` | u32, clip frames | +0x3e0 | +0x1cc | live | `14084B760`, `140860780` | How much of the run-in of a trap motion may be skipped so that the foot meets the ball in time (five motions have 10 in the exe). Higher: more late traps succeed and look abrupt. Lower: more balls run through. |
| `trapCutFrame.fast` | u32, clip frames | +0x3e4 | +0x1d0 | live | `140860780` | The same for motions whose touch comes sooner than that and for three classes of short traps. |

### Body and looks

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `afterCollision.hitAfterFrame` | u32, 60ths | +0x70 | +0x8 | live | `14079E990` | So long after the touch the ball may bounce off the trapping man again; then the parts below are taken out. |
| `afterCollision.noHit.foot` | bool | +0x60 | +0xc | live | `14079E990` | On: his feet let the ball through from then on. Off: a man can still knock his own trapped ball away. |
| `afterCollision.noHit.reg` | bool | +0x61 | +0xd | live | `14079E990` | The same for the lower legs ("reg" is leg). |
| `afterCollision.noHit.thigh` | bool | +0x62 | +0xe | live | `14079E990` | The same for the thighs. |
| `animeBlend.use` | bool | +0x88 | +0x18 | read, switched off | `14084B650` | On: the blend into a trap motion lasts `frames * rate`. Off: half its frames, or between 1/15 and 2/15 s. |
| `animeBlend.changeAnimeBlendRate` | f32, factor | +0x80 | +0x10 | read, switched off | `14084B650` | The rate when the way of moving changes. |
| `animeBlend.defaultBlendRate` | f32, factor | +0x84 | +0x14 | read, switched off | `14084B650` | The rate otherwise. |

### Pad only

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `throughCommandType` | u32, 0 or 1 | +0x40 | +0x1b0 | live | `1407A0410`, `1408B94E0` | Which buttons make a man let a ball run through: 0 = the older scheme, 1 = the current one. |
| `stopTrap.use` | bool | +0x3b4 | +0x1ac | read, switched off | `1408B93F0` | On: letting go of the stick before the ball comes and touching it again within inputTime asks for a stop trap. |
| `stopTrap.inputTime` | f32, s | +0x3b0 | +0x1a8 | read, switched off | `1408B93F0` | See above. |
| `trapChapeuAuto` | bool | +0x48 | +0x1c8 | no reader found | - | No reader found. The flick over the opponent is decided elsewhere. |
| `trapLoss` | bool | +0x50 | +0x1d4 | no reader found | - | No reader found. |
| `trapLossDashOnly` | bool | +0x51 | +0x1d5 | no reader found | - | No reader found. |
| `autoR2.checkEnemyFutureFrame` | f32 | +0xa0 | +0x2c | no reader found | - | No reader found: no automatic sprint cancel comes from here. |
| `autoR2.checkSectorDist` | f32 | +0xa4 | +0x30 | no reader found | - | as the row above |
| `autoR2.checkSectorWidth` | f32 | +0xa8 | +0x34 | no reader found | - | as the row above |

## Worth measuring

`touchAfterSec.defence` 0.16 against 0.40 (interceptions per match), `offsetPos_Run_Run` 1.25 against 3.0 (distance ball to man
a third of a second after the trap), `reactionTrapBall.checkTime` 0 against 0.3.
