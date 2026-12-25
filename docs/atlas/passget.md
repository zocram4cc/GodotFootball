# passget.o (constant_player.bin)

**What it governs.** Running to meet a pass: when the human may steer the receiver himself, and how late a poor defender starts
for a ball. Most of the names in it lead nowhere.

**The strongest knobs**

1. `defence.*`: the seconds a defender loses going for a ball that does not come towards him, by Defensive Awareness. The only knob
   here that shapes a match of two computers.
2. `inputMovePosition.enable`: whether the human can move the receiver off the line of the pass.
3. `inputMoveAir.*`: the same under a high ball.
4. `ballFollowNeutral.*`: whether the receiver waits for a slow ball with the stick let go.

**Traps**

- 24 of 43 fields have no reader we could find: all of `autoFrontMove`, `positionAdjust*`, `trapStopThink*`, `ballAvoidEnable`,
  `ballArrivalFastSec`, `openBodyMaxValue`, `manualPassGetRate` and the sizes in `inputMoveAir`.
- `neutralTrapAutoFront` is a speed in km/h that the receiver must reach. At its stock value no man can, so the rule never fires.
- `defence.paraMax` above 99 is allowed and means that even the best defender keeps part of the delay.

## The defender's delay

Seen in code, `1404F0E50`, which reckons for each man how soon he can get to the ball; the first of them becomes the man who goes
(`1404FB380`). `DA` is his Defensive Awareness.

```
late  = secMin + (secMax - secMin) * clamp((paraMax - DA) / (paraMax - paraMin))                        s
```

In words: a defender with high Defensive Awareness reacts at once, one with low awareness some tenths of a second later.

It counts only if he has to turn: the way to the ball lies more than 60 degrees off, and two further factors for speed and distance
(0 to 1, in the exe) are multiplied in. Another 0.4 s for whoever is not already going for the ball is in the exe.

## For the patch

Worked out from the code with the installed values. What it changes over a whole match is known only where this page says *measured*.

| installed | what the code makes of it | other values |
|---|---|---|
| `defence.secMin` 0, `.secMax` 0.35, `.paraMin` 20, `.paraMax` 120 | The delay before a defender goes for a pass now depends on Defensive Awareness: 0.28 s for 40, 0.07 s for 99. In stock it is 0.4 s for everybody. **Everybody intercepts more**, good defenders much more. | For the same spread without more interceptions in sum: `secMax` 0.6, `secMin` 0.2, `paraMin` 40, `paraMax` 99. |
| `ballFollowNeutral...` | Not to be told from stock. |  |

## Fields

### Defenders

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `defence.secMin` | f32, s | +0x9c | +0x44 | live | `1404F0E50` | Delay at paraMax and better. |
| `defence.secMax` | f32, s | +0x98 | +0x40 | live | `1404F0E50` | Delay at paraMin and worse. Higher: passes behind and beside poor defenders get through. Lower: everybody intercepts. |
| `defence.paraMin` | f32, Defensive Awareness | +0x94 | +0x3c | live | `1404F0E50` | Up to here the full delay. Values below 40 mean that nobody has the full delay. |
| `defence.paraMax` | f32, Defensive Awareness | +0x90 | +0x38 | live | `1404F0E50` | From here only secMin. Higher: good defenders are slower too. |

### Steering the receiver (human players)

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `inputMovePosition.enable` | bool | +0xe0 | +0x68 | live | `1409370E0`, `140938440`, `14093AA80`, `14093E2F0`, `140945EC0`, `140948FD0` | On: with the stick to one side (22.5 or 60 to 150 degrees off the line of the ball) he steps across the ball's way, or comes to meet it. Off: he runs his own line until the touch. Six functions ask it. |
| `nextPlayEnable` | bool | +0x28 | +0x74 | live | `140945EC0` | On: while he waits he may already set himself for the next action. Off: not. |
| `inputMoveAir.enable` | bool | +0xc8 | +0x50 | live | `140935F90`, `1409360E0` | On: under a high ball the stick moves him. Off: he goes to the landing point alone. |
| `inputMoveAir.inputR2` | bool | +0xc9 | +0x51 | live | `1409358B0`, `140935920`, `140935F90` | On: with the button held he goes any way, without it only along the ball's line (not 45 to 135 degrees across it). Off: he may go any way only while one other man, whom the approach watches, is within 1.5 m. |
| `inputMoveAir.ballBound` | bool | +0xc0 | +0x48 | live | `1409360E0` | On: the height is taken where the ball starts to fall before the meeting point. Off: where it is now. |
| `inputMoveAir.ballHeight` | f32, m | +0xc4 | +0x4c | live | `1409360E0` | The ball must be higher than this for it. Lower: works for half-high balls too. |
| `inputMoveAir.targetDist` | f32 | +0xd4 | +0x64 | no reader found | - | No reader found. |
| `inputMoveAir.moveRange.length` | f32 | +0xa0 | +0x54 | no reader found | - | No reader found. |
| `inputMoveAir.moveRange.side` | f32 | +0xa4 | +0x58 | no reader found | - | as the row above |
| `inputMoveAir.moveRangeFree.length` | f32 | +0xb0 | +0x5c | no reader found | - | as the row above |
| `inputMoveAir.moveRangeFree.side` | f32 | +0xb4 | +0x60 | no reader found | - | as the row above |
| `ballFollowNeutral.ballAngle` | f32, deg | +0x80 | +0x2c | live | `14093BEA0` | With the stick let go he moves with the ball only if his way and the ball's differ by less than this. |
| `ballFollowNeutral.ballSpeedMin` | f32, km/h | +0x88 | +0x34 | live | `14093BEA0` | And the ball is faster than this. |
| `ballFollowNeutral.ballSpeedMax` | f32, km/h | +0x84 | +0x30 | live | `14093BEA0` | And slower than this. Higher: he follows harder passes instead of standing still. |
| `ballFollow.eneble` | bool | +0x70 | +0x29 | read, switched off | `140934B40` | On: a human can ask the receiver to run along with the ball by a button. |
| `ballFollow.inputR1` | bool | +0x71 | +0x2a | read, switched off | `140934B40` | Which button; asked only if `eneble` is on, and both must be on. |
| `neutralTrapAutoFront` | f32, km/h | +0x24 | +0x70 | read, no effect at stock | `1409F8A50` | A receiver faster than this gets another answer for his first touch when the stick is let go (forward, from the name, not proven). At stock above any man's speed; 20 would let running receivers take the ball along. |

### Switches of the approach

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `thinkPressFilterUntilTargetBallThrough` | bool | +0x40 | +0x8c | read, switched off | `140947A00` | On: until the ball has passed the point he goes for, he does not look for opponents who press him. |
| `trapRunReceiveMotionFreeMove` | bool | +0x41 | +0x8d | read, switched off | `14093CBD0` | With the next one it selects the motions tried for a trap on the run. Both off or both on: free running and steps. This one alone: only free running. |
| `trapRunReceiveMotionStepMove` | bool | +0x42 | +0x8e | read, switched off | `14093CBD0` | This one alone: only steps. (Which flag stands for which kind is from the name, not provens.) |

### Without a reader

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `autoFrontMove.enable` | bool | +0x60 | +0x8 | no reader found | - | No reader found. |
| `autoFrontMove.moveKind` | u32 | +0x64 | +0xc | no reader found | - | as the row above |
| `autoFrontMove.pressure.circleDist` | f32 | +0x50 | +0x10 | no reader found | - | as the row above |
| `autoFrontMove.pressure.mode` | u32 | +0x54 | +0x14 | no reader found | - | as the row above |
| `autoFrontMove.pressure.secDiff` | f32 | +0x58 | +0x18 | no reader found | - | as the row above |
| `autoFrontMove.pressure.thinkDelay` | bool | +0x5c | +0x1c | no reader found | - | as the row above |
| `autoFrontMove.slowMoveEnable` | bool | +0x6c | +0x20 | no reader found | - | as the row above |
| `ballArrivalFastSec` | f32 | +0x4 | +0x24 | no reader found | - | No reader found. |
| `ballAvoidEnable` | bool | +0x8 | +0x28 | no reader found | - | No reader found. |
| `manualPassGetRate` | f32 | +0x20 | +0x6c | no reader found | - | No reader found. |
| `openBodyMaxValue` | f32 | +0x2c | +0x78 | no reader found | - | No reader found. |
| `passGetThroughNoTrap` | bool | +0x30 | +0x7c | no reader found | - | No reader found. |
| `positionAdjustAngleSubMax` | f32 | +0x34 | +0x80 | no reader found | - | No reader found. |
| `positionAdjustEnable` | bool | +0x38 | +0x84 | no reader found | - | as the row above |
| `positionAdjustSide` | f32 | +0x3c | +0x88 | no reader found | - | as the row above |
| `trapStopThinkEnemyFarFoot` | bool | +0x43 | +0x8f | no reader found | - | No reader found. |
| `trapStopThinkEnemyFrameDiffSec` | f32 | +0x44 | +0x90 | no reader found | - | as the row above |
| `trapStopThinkStrongerFoot` | bool | +0x48 | +0x94 | no reader found | - | as the row above |
| `trapStopThinkStrongerFootBallSpeedKph` | f32 | +0x4c | +0x98 | no reader found | - | as the row above |

## Worth measuring

`defence.secMax` 0.35 against 1.5 with `paraMax` 120 (interceptions per match).
