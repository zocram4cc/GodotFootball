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

@fields
### When a man may touch the ball
touchAfterSec.offence | live | s | Wait after the pass of a team-mate, and for the man who has the ball. Lower: one-touch football, passes at close range are taken. Higher: receivers let balls run past.
touchAfterSec.defence | live | s | Wait for a free ball the other side played, plus 0.1 s for poor Ball Winning. Higher: passes slip through defenders, dribblers get away with loose touches. Lower: every pass near a defender is cut out.
touchAfterSec.defenceKeep | live | s | Wait for the ball another man owns; also read by the tackle side (`140971450`), which lets a defender step in once it is over. Lower: the ball is picked off a dribbler's foot at once.
touchAfterSec.shoot | live | s | Wait after a shot up to 80 km/h, for everybody except the keeper's own catching. Higher: shots go through bodies that cannot react; blocks are a different object (`block.o`).
touchAfterSec.shootSpeedBall | live | s | The same after a shot above 80 km/h.
reactionTrapBall.use | live | | Switch of the whole group.
reactionTrapBall.checkTime | live | s | Every trap is refused until this time after the last event, for every man. 0 = off. The bluntest reaction knob there is.
reactionTrapBall.reactionIK | live | | Off: the foot no longer reaches for the ball by inverse kinematics on reaction traps. Looks, not play.
reactionTrapBall.reactionOwnBall.use | live | | Whether the times below hold for balls of the own side.
reactionTrapBall.reactionEnemyBall.use | live | | Whether they hold for balls of the other side.
reactionTrapBall.reactionBoundBall.use | live | | Whether they hold for rebounds; checked before the other two.
reactionTrapBall.*paraMin.reactionBallSpeed | live | km/h | Ball speed from which the reaction time is asked at all, for a man with Ball Control 40. Slower balls: no wait. `groundBall` is a ball lower than a fixed share of his height, `airBall` one above it.
reactionTrapBall.*paraMax.reactionBallSpeed | live | km/h | The same for Ball Control 99; in between a straight line. Above paraMin: good men need no reaction time up to faster balls.
reactionTrapBall.*paraMin.reactionTime | live | s | Reaction time of a man with Ball Control 40. Until it is over the quick trap motions are barred. Higher: poor men take fast balls only with the plain motions, or not.
reactionTrapBall.*paraMax.reactionTime | live | s | The same for Ball Control 99.
### Where the first touch goes
ballForceDirect.blendStartAfterFrame | live | 60ths | How long after the touch the ball should be at the target point. With the same offset, higher means a softer, slower touch; lower a harder one.
ballForceDirect.blendStartFrame.offsetPos_Idle_Idle | live | m | Distance of that point when he stands and wants to stay. Higher: the ball springs off him.
ballForceDirect.blendStartFrame.offsetPos_Idle_Run | live | m | From standing into a run. With the dash button held it goes through `runDashSetting`; with a burst through `burstSetting`. After a jump-band trap the exe adds 0.25.
ballForceDirect.blendStartFrame.offsetPos_Idle_Dash | live | m | From standing into a sprint.
ballForceDirect.blendStartFrame.offsetPos_Run_Idle | live | m | Stopping out of a run.
ballForceDirect.blendStartFrame.offsetPos_Run_Run | live | m | The common trap on the move.
ballForceDirect.blendStartFrame.offsetPos_Run_dash | live | m | Out of a run into a sprint: how far he knocks it past his man.
ballForceDirect.blendStartFrame.offsetPos_Dash_Idle | live | m | Stopping out of a sprint.
ballForceDirect.blendStartFrame.offsetPos_Dash_Run | live | m | Slowing out of a sprint.
ballForceDirect.blendStartFrame.offsetPos_Dash_Dash | live | m | Sprint to sprint. Higher: faster breaks, more balls for the keeper.
ballForceDirect.runDashSetting.ratio | live | factor | With the dash button and a target "Run": offset * ratio, then clamped to min and max. Only visible if the product lies between them.
ballForceDirect.runDashSetting.min | live | m | Lowest result. At stock equal to max, so it alone sets the dashing trap.
ballForceDirect.runDashSetting.max | live | m | Highest result.
ballForceDirect.burstSetting.ratio | live | factor | The same for the burst (double dash) touch, applied after `runDashSetting`.
ballForceDirect.burstSetting.min | live | m | Lowest result; at stock equal to max.
ballForceDirect.burstSetting.max | live | m | Highest result.
ballForceDirect.kickBasis.offsetPos_Idle | live | m | Distance used instead when a kick is already waiting: how the ball is laid up for the pass or shot, standing.
ballForceDirect.kickBasis.offsetPos_Run | live | m | The same, running. Higher: he has to run after his own lay-up.
ballForceDirect.kickBasis.offsetPos_Dash | live | m | The same, sprinting.
ballForceDirect.blendStartSpeed.use | off | | On: the nine offsets above are replaced by the speed rule below.
ballForceDirect.blendStartSpeed.speed_0 | off | m | Offset at speed 0. (The rule is called with speed 0 always, so only this one of the three can ever matter: `140855D70` passes the constant 0.)
ballForceDirect.blendStartSpeed.speed_15 | off | m | Offset at 15 km/h. Never reached, see above.
ballForceDirect.blendStartSpeed.speed_28 | off | m | Offset at 28 km/h. Never reached, see above.
ballForceDirect.blendStartSpeed.dashOfRun | off | m | Added with the dash button when the target is "Run".
ballForceDirect.blendStartSpeed.burst | off | m | Added on a burst.
ballForceDirect.cancelFrameOffsetPos | dead | | No reader found.
ballForceDirect.cancelFrame.* | dead | | No reader found.
ballForceDirect.rateCollisionSpin | dead | | No reader found.
ballForceDirect.use | dead | | No reader found; the direct method is always on.
### How clean the touch is
ballControlRate | live | factor | Multiplies the control quality `q` of every man after the clamp. 0.8: the best man traps like Ball Control 87. Above 1 the error terms `(1 - q)` turn negative for good men, so 1 is the sensible ceiling.
ballControlWeekFootDownLimit | live | points | Taken off Ball Control with the weaker foot: all of it at weak foot accuracy 1, nothing at the highest. Higher: men turn onto their good foot or lose the ball.
staggerTrapHeight | live | m | Highest ball a stumbling or falling man can still take. On his feet the limit is 3 m, in the exe.
reachOut.use | live | | Off: no second try with a stretched leg when no normal trap reaches a ball faster than 40 km/h.
reachOut.ballSpeed | dead | | No reader found; `14085F240` has 40 km/h written in.
reachOut.reach | dead | | No reader found.
ballInAngle.use | off | | On: a trap motion is only allowed when the ball comes within 30 degrees of the direction it was made for. Off: any direction, so men take balls with motions that do not fit.
ballInAngle.angleOpen | live | | Widens the window of directions for the turning and side-foot trap motions (at least 45 degrees to the near side, 135 or 180 to the far side). Off: only the window of the motion itself; fewer turns on the first touch.
### Taking the ball off an opponent by trapping it
defenseTrap.use | live | | On: the rules below decide whether a defender may simply control the ball at an opponent's feet. Off: an older rule that refuses more by angles.
defenseTrap.checkBallHeight | live | m | He may not, while the ball is lower than this **and** farther from him than checkBallLimitRange **and** rises or falls slower than checkBallMoveVecY **and** the opponent will be within 1.5 m of it. Lower: defenders nick low balls more often.
defenseTrap.checkBallLimitRange | live | m | The ball must be this close to him before the refusal is lifted. Higher: easier for the defender.
defenseTrap.checkBallMoveVecY | live | km/h | Vertical speed above which the ball counts as loose. Lower: any bounce frees it.
defenseTrap.checkDistKeepPlayerToBall | dead | | No reader found. The 1.75 m is in the exe (`140971450`), and grows by up to 1 m when the two men face each other.
defenseTrap.custom.* | dead | | No reader found.
### Under pressure
busyTrapControl.use | live | | Switch of the group (`1409FBCE0`).
busyTrapControl.busyTime | live | s | For so long after the last event by somebody else, on a ball faster than 13.5 km/h, the direction of the first touch is limited. Higher: interceptors stop the ball dead for longer instead of turning away with it.
busyTrapControl.stopTrapStopTurnAngle | live | deg | Turn from which a slow or standing man must stop the ball. At -1 every turn is too much, so he always stops it. Raise it to let him turn.
busyTrapControl.runTrapStopTurnAngle | live | deg | The same for a man running fast in the direction he faces.
busyTrapControl.checkMyBallPass | live | | Off: passes of the own side are free of all this. On: the limits hold for them too.
### What he may do next
hitAfterCancel.hitAfterCancelFrameLimit | live | 60ths | Latest moment after the touch at which a trap gives way to the next action.
hitAfterCancel.frameRange | live | 60ths | Extra wait for poor control: `wait = own end of the motion + frameRange * (1 - q)`, `q = clamp((Ball Control - min) / (max - min))`, never past the limit above. In words: the poorer his control, the longer he is tied to the trap. Higher: the gap between good and poor men in quickness after the touch grows.
hitAfterCancel.parameterRange.min | live | Ball Control | Up to here the full extra wait.
hitAfterCancel.parameterRange.max | live | Ball Control | From here none.
cancel.hitBefore.jumpStartFrame | live | 60ths | In jumping traps, how long after the take-off begins he can still break off into another action.
animeCancelFrame.use | off | | On: the two times below are added to the moment a trap may be left.
animeCancelFrame.hitFrameBase | off | | On: counted from the touch; off: added to the normal moment.
animeCancelFrame.kickAddTime | off | s | For leaving into a pass or shot.
animeCancelFrame.otherAddTime | off | s | For leaving into anything else.
trapCutFrame.default | live | clip frames | How much of the run-in of a trap motion may be skipped so that the foot meets the ball in time (five motions have 10 in the exe). Higher: more late traps succeed and look abrupt. Lower: more balls run through.
trapCutFrame.fast | live | clip frames | The same for motions whose touch comes sooner than that and for three classes of short traps.
### Body and looks
afterCollision.hitAfterFrame | live | 60ths | So long after the touch the ball may bounce off the trapping man again; then the parts below are taken out.
afterCollision.noHit.foot | live | | On: his feet let the ball through from then on. Off: a man can still knock his own trapped ball away.
afterCollision.noHit.reg | live | | The same for the lower legs ("reg" is leg).
afterCollision.noHit.thigh | live | | The same for the thighs.
animeBlend.use | off | | On: the blend into a trap motion lasts `frames * rate`. Off: half its frames, or between 1/15 and 2/15 s.
animeBlend.changeAnimeBlendRate | off | factor | The rate when the way of moving changes.
animeBlend.defaultBlendRate | off | factor | The rate otherwise.
### Pad only
throughCommandType | live | 0 or 1 | Which buttons make a man let a ball run through: 0 = the older scheme, 1 = the current one.
stopTrap.use | off | | On: letting go of the stick before the ball comes and touching it again within inputTime asks for a stop trap.
stopTrap.inputTime | off | s | See above.
trapChapeuAuto | dead | | No reader found. The flick over the opponent is decided elsewhere.
trapLoss | dead | | No reader found.
trapLossDashOnly | dead | | No reader found.
autoR2.* | dead | | No reader found: no automatic sprint cancel comes from here.
@end

## Worth measuring

`touchAfterSec.defence` 0.16 against 0.40 (interceptions per match), `offsetPos_Run_Run` 1.25 against 3.0 (distance ball to man
a third of a second after the trap), `reactionTrapBall.checkTime` 0 against 0.3.
