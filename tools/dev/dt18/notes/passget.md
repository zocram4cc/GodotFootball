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

@fields
### Defenders
defence.secMin | live | s | Delay at paraMax and better.
defence.secMax | live | s | Delay at paraMin and worse. Higher: passes behind and beside poor defenders get through. Lower: everybody intercepts.
defence.paraMin | live | Defensive Awareness | Up to here the full delay. Values below 40 mean that nobody has the full delay.
defence.paraMax | live | Defensive Awareness | From here only secMin. Higher: good defenders are slower too.
### Steering the receiver (human players)
inputMovePosition.enable | live | | On: with the stick to one side (22.5 or 60 to 150 degrees off the line of the ball) he steps across the ball's way, or comes to meet it. Off: he runs his own line until the touch. Six functions ask it.
nextPlayEnable | live | | On: while he waits he may already set himself for the next action. Off: not.
inputMoveAir.enable | live | | On: under a high ball the stick moves him. Off: he goes to the landing point alone.
inputMoveAir.inputR2 | live | | On: with the button held he goes any way, without it only along the ball's line (not 45 to 135 degrees across it). Off: he may go any way only while one other man, whom the approach watches, is within 1.5 m.
inputMoveAir.ballBound | live | | On: the height is taken where the ball starts to fall before the meeting point. Off: where it is now.
inputMoveAir.ballHeight | live | m | The ball must be higher than this for it. Lower: works for half-high balls too.
inputMoveAir.targetDist | dead | | No reader found.
inputMoveAir.moveRange* | dead | | No reader found.
ballFollowNeutral.ballAngle | live | deg | With the stick let go he moves with the ball only if his way and the ball's differ by less than this.
ballFollowNeutral.ballSpeedMin | live | km/h | And the ball is faster than this.
ballFollowNeutral.ballSpeedMax | live | km/h | And slower than this. Higher: he follows harder passes instead of standing still.
ballFollow.eneble | off | | On: a human can ask the receiver to run along with the ball by a button.
ballFollow.inputR1 | off | | Which button; asked only if `eneble` is on, and both must be on.
neutralTrapAutoFront | gated | km/h | A receiver faster than this gets another answer for his first touch when the stick is let go (forward, from the name, not proven). At stock above any man's speed; 20 would let running receivers take the ball along.
### Switches of the approach
thinkPressFilterUntilTargetBallThrough | off | | On: until the ball has passed the point he goes for, he does not look for opponents who press him.
trapRunReceiveMotionFreeMove | off | | With the next one it selects the motions tried for a trap on the run. Both off or both on: free running and steps. This one alone: only free running.
trapRunReceiveMotionStepMove | off | | This one alone: only steps. (Which flag stands for which kind is from the name, not provens.)
### Without a reader
autoFrontMove.* | dead | | No reader found.
ballArrivalFastSec | dead | | No reader found.
ballAvoidEnable | dead | | No reader found.
manualPassGetRate | dead | | No reader found.
openBodyMaxValue | dead | | No reader found.
passGetThroughNoTrap | dead | | No reader found.
positionAdjust* | dead | | No reader found.
trapStopThink* | dead | | No reader found.
@end

## Worth measuring

`defence.secMax` 0.35 against 1.5 with `paraMax` 120 (interceptions per match).
