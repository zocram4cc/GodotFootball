# basePosition.o (constant_team.bin)

**What it governs.** The shape of the team: how high the back line stands, how far apart the lines are, how wide each line is, how it moves with the ball, and how fast men go back to their places.

**The strongest knobs**

1. `dfLineCenterAdjustMax`, `dfLineCenterAdjustMin`: at which place of the ball the back line is at its highest and its deepest.
2. `lengthDf`, `lengthDf_Retreat` (defending) and `lengthOf` (attacking): the length of the block from the back line to the forwards.
3. `closeRate_DF_FW`: where between them the midfield stands.
4. `dfLineWidth_3`, `_4`, `_5` and `minWidth`: how wide a line is.
5. `lastLineCloseMaxRate`, `dfLineCloseRate`: how much it closes up towards the ball.

**Traps**

- **99 of its 220 values have no reader**, among them famous ones: `pressRate`, `slide...`, `transition...`, all `gks...` for the short goal kick except `gksWidthZ`, `attackLevel...`, `adjustXFromAttackAwareness3/4`, `dfUserPositionAdjust...`, `coverRateZ`,
  `sideBackPushUpRate`, `freekickAttack...`, `cornerKickOffencePlayerNumber`, `wideRate`.
- `marginPredictionFrameAdjust` is multiplied by 0 in the exe (`1405BD85B`).
- The numbers of the type `u32` like `sideClose`, `pushUpSideBack`, `slowDownPassFrame`, `adjustMoveEnemySide` are **switches**: 0 is off, everything above is on. 3 does not do more than 1.
- The back line never goes past the halfway line, never deeper than 47 m from it, and never nearer to the ball than `marginTargetLineX`, whatever you set.
- All places are **targets**. How fast the line gets there is the legs of the men: a value that moves the target by 10 m opens holes until they have run it.

Coordinates here: metres from the centre spot, plus is towards the opponents' goal. "Attack level" is the state from 0 (all back) to 4 (all forward) that the coach's strategy sets; 2 is normal.

## The calculation

### Back line without the ball, `1405F9EB0`

```
hi = 31.5 + dfLineCenterAdjustMax + a          ball there or farther: line at its highest
lo = -10.5 + dfLineCenterAdjustMin + a         ball there or nearer: line at its deepest
a  = Frontline Pressure:  adjustDefenceLine_ForeCheck - 10 * (Defensive Line - 1)/9
     All-out Defence:     adjustDefenceLine_Retreat + up to 5 for a low Defensive Line
     both less adjustDefenceLine_strategy_defensive at attack level below 3,  plus adjustDefenceLine_strategy_levelup in one state of the team
line = from -35 to -5 as the ball goes from lo to hi      (Gegenpress: the deep end is 5 m higher)
line = at most ball + marginTargetLineX * k               (k from the exe if keepDfTargetLineX is on, else 1)
line = between -47 and 0
then up by   depth between midfield and back line / adjustDiv * k          k = 1 while the "line score" is mfLineScore_adjustMax or less, 0 at 200        1405EFBD0
```

In words: a **lower** `hi` and `lo` make the line come up **earlier**. All four `adjustDefenceLine...` work this way round: more negative means a higher line.

### Forwards without the ball, `1405F9EB0`

```
length = lengthDf or lengthDf_Retreat, down to lengthDf_SuperRetreat at attack level 1 and 0;  plus 10 .. 0 m by the level of the team
front  = line + length - (Compactness - 1) * adjustXCompactFW,   not behind the ball at times,   between -6 and 41.6
```

In words: `lengthDf` is the length of the block. Low is compact in depth.

### Midfield without the ball, `1405FA990`

```
part = closeRate_DF_FW   (towards closeRate_DF_FW_Retreat with the ball deep in the own half)   0 = on the back line, 100 = on the forwards
     - closeRate_MF_adjustX * (how far the ball has come past)      never below closeRate_DF_FW - closeRate_MF_adjustX
     + adjustCloseRate_stratagy_defensive - closeRate_MF_adjustX_stratagy_defensive ...         at low attack levels
the exe puts 40 for All-out Defence, and for a team told to swarm the box, whatever you enter
rear edge at least minDistMF_DF from the back line  (minDistMF_DF_stratagy_defensive at low levels)
```

In words: higher `closeRate_DF_FW` puts the midfield nearer to the forwards and leaves more room in front of the defence.

### With the ball, `1405FB6F0`, `1405FB2D0`

```
front = from (8 * level/4 - 4) to 43 m,   as the ball goes from (adjustBackOF - 36) to (36 + adjustFrontOF)
line  = front - lengthOf * (1 - 0.5 * dfLineRate),    between -36 and 2
kick-off:   line = kickoffDfLineX,  front = line + lengthOf (at most 33)
midfield    part mfLineRate (+ up to 0.2) of the way from the back line to the forwards, at least minDistMF_DF and minDistMF_FW from them
```

In words: `lengthOf` holds the block together while attacking; higher keeps the defenders back. `adjustFrontOF` decides how soon the forwards are fully up.

### Width, `140688300`, `14063F230`

```
half = dfLineWidth_3 / _4 / _5  by the number of men in the line    (10 for fewer; dfLineWidth_Corner at the opponents' corner)
     - adjustZCompact * (Compactness - 5.5)/4.5  - 6 at attack level 0
     between (men - 1)/2 * minWidth  and  29                           (minWidth_stratagy_defensive at low levels, minWidth_GoalKick at a goal kick)
with the ball near the back line it closes to  dfLineCloseRate (+ 0.4 or 0.25 for weak teams) of that,  by lastLineCloseMaxRate;  fully once the ball is behind the line
```

In words: `dfLineWidth_4` is half the distance between the two full backs. Lower `lastLineCloseMaxRate` keeps them wide while the ball comes close.

### Places within a line, `140682770`, `140686190`, `140683DB0`, `140685800`

```
dfForceAverageZ on: the men of the back line stand at equal distances
dfAdjustZ on: a man moves towards the ball's height across by up to dfAdjustZRateMax percent, full at dfAdjustZCheckWidthMin and at dfAdjustZCheckLenMin along,
              nothing beyond dfAdjustZCheckWidthMax + ...Min and dfAdjustZCheckLenMax
midfielders drift towards a free space by  spaceCoverRate (+ adjustSpaceCoverRate with the ball far away)  of the gap
neighbours never farther apart than  limitBesideWidth  (limitBesideWidth_df in the back line), up to 5 m more with the ball far across;  corrected by 6 m at most
```

### With the ball: across, `140680980`, `14067BC10`, `14067D6D0`

```
closePenetrateZRate: percent by which wide men come inwards near the opponents' goal
sideClose on: men on the side away from the ball come inwards by sideCloseRate percent
offenceZposiAdjust on: the widest man on the ball's side goes to the touchline; near the opponents' line the wish ends,
              beginning offenceZposiAdjustDist earlier than 18 m into their half
marginSide: distance to the touchline kept, plus 10 (5) of the exe
```

### Going back to the place, `1405C0630`, `1405BDCA0`

```
sprint if the way is longer than  forceDashDistDefence / forceDashDistOffence     (defending: plus 5 * Defensive Awareness term with the ball within 6 m)
run otherwise;  jog and walk below 8 to 2 m, from the exe;  one pace slower with little stamina (under a half)
slowDownPassFrame on:  attacking, he slows down as long as he is still in time for the pass
```

In words: `forceDashDist...` low costs stamina and closes holes sooner. `forceJogDist` and `forceWalkDist` have no reader.

### Changing places back, `1405CC6F0`

Two men who have swapped places swap back (`returnControlSide` on) once their ways are longer than `checkReturnDist`, or the ball is farther than `checkReturnDistX` along or `checkReturnDistZ` across; every limit is lower by `adjustReturnDist` for a pair that has already begun.

### Dead balls

```
kick-off shape back to normal: over about 3 s, faster by setPlayDeclineRate (a second), or as a high kick comes down (setplayToInplayHeightMax/Min)     14051D510
goal kick:      line dfLineRate_goalKick (short) ; width gklWidthZ (long), gksWidthZ (short), adjustDfLineWidth_GoalKick ;
                long: the men move to the point gklBaseX along and gklBaseZRate of the half width across, by gklSupportRate percent, along by gklAdjustRateX percent     1405F3530
free kick:      men close to the ball's side by baseCloseZRate_FreeKick (+ adjustCloseZRate_FreeKick) percent                                        1405F7090
                and along by maxCloseXRate_FreeKick percent, growing as the ball goes from diffRestartX_Start to diffRestartX_End m from the goal line   1405F0C00
                nearest helper at supportDist_FreeKick (+ adjustSupportDist_FreeKick) m, adjustAngle_FreeKickSupport degrees                          1405F7580
                target at baseDist_FreeKick, adjustX_FreeKick from the line, adjustZ_FreeKick across, margin_restartX past the ball                    1405F95A0
throw-in:       width throwinWidthZ
corner against: midfield at cornerkickDefenceMFWidth percent
```

## For the patch

| field | now | instead |
|---|---|---|
| `dfLineCenterAdjustMax` -8, `...Min` -20, `adjustDefenceLine_ForeCheck` -9 | The line is up as soon as the ball is 5 to 15 m into the other half and starts to climb with the ball deep in the own half: a very high line that steps up early. | -8 / -20 is right for that. For the same height but later stepping up, raise `...Min` only. |
| `lengthDf` 46, `lengthOf` 40 | The block is up to 11 m longer than in the stock game, with more room between the lines. | |
| `closeRate_DF_FW` 52 | The midfield stands halfway, but only in teams without All-out Defence. | For those with it nothing can be done here: 40 is in the exe. |
| `mfAdjustMaxRateX` 2.5 | It is a share of the midfield's depth (stock 0.2). Above 1 the rear edge would lie behind the back line, so `minDistMF_DF` alone decides. | 1 does the same. |
| `lastLineCloseMaxRate` 0.34 | The back line stays wide with the ball in front of it, and closes only when it is passed. | Towards 0.8 for a line that closes in time. |
| `jogMfLineScore` 100 | Defenders already in line jog instead of running in all situations. | |
| `slowDownPassFrame`, `slowDownFw`, `slowDownDefenceLine` 0 | Off: men go to their places at full pace even with time to spare. More tired legs, tighter lines. | |
| `pushUpSideBack` 3 | The same as 1: the switch is on. | |
| `marginPredictionFrameAdjust` 0 | The same as 120: without effect. | |
| `setPlayDeclineRate` 0.12 | After a restart the shape of the dead ball lasts twice as long. | |

## Fields

@fields
adjustAngle_FreeKickSupport | live | degrees | Side step of the nearest helper at a free kick.
adjustBackOF | live | m | Attacking: how deep the ball must be for the forwards to be at their deepest. Higher: they come back sooner.
adjustCloseRate_stratagy_defensive | live | percent | Midfield part added at low attack levels. Negative: deeper.
adjustCloseZRate_FreeKick | live | percent | Added to the closing towards the ball's side at a free kick.
adjustDefenceLine_ForeCheck | live | m | Frontline Pressure: shift of both ball limits. More negative: higher line.
adjustDefenceLine_Retreat | live | m | The same for All-out Defence.
adjustDefenceLine_strategy_defensive | live | m | Taken off the limits at low attack levels.
adjustDefenceLine_strategy_levelup | live | m | Added to the limits in one state of the team. More negative: higher line.
adjustDfLineWidth_GoalKick | live | m | Taken off half the width at a goal kick.
adjustDiv | live | number | Divides the depth between midfield and back line: by the result the back line moves up (`1405EFBD0`), and men are counted to it (`1405CF310`). Higher: less of both.
adjustFrontOF | live | m | Attacking: where the ball must be for the forwards to be fully up. More negative: sooner.
adjustGapDfLineAction | live | switch | The two centre backs keep to one line: the one who is behind the other comes up, the one in front drops (`140950B10`, `140950890`).
adjustGapDfLine | live | switch | The same by a change of pace, from 3 m of gap (`140950E20`). It also works at one place where the switch is not asked for.
adjustMoveEnemySide | live | switch | Men on their way forwards slow down when they are already ahead of the ball, or go faster when needed (`1409510D0`).
adjustReturnDist | live | m | Hysteresis for swapping places back.
adjustSetplay | live | switch | Places for dead balls. Off: the shape of open play.
adjustSlideMoveSpeed | live | switch | One pace faster for a way across of more than 8 m (`140954470`).
adjustSpaceCoverRate | live | share | Added to `spaceCoverRate` with the ball far away.
adjustSupportDist_FreeKick | live | m | Added to the helper's distance at a free kick in the own half.
adjustX_FreeKick | live | m | Distance from the goal line kept by the target of a free kick.
adjustXCompactFW | live | m | How much each step of Compactness shortens the block.
adjustZCompact | live | m | How much Compactness narrows (above 5.5) or widens a line.
adjustZ_FreeKick | live | m | Shift across of the target of a free kick.
backOffsideLine | live | switch | A man in an offside place hurries back (`1405BC950`).
ballSideOpen | live | switch | The across placement of the ball's side at all (`14067D6D0`).
baseCloseZRate_FreeKick | live | percent | Closing towards the ball's side at a free kick, the kicker's team.
baseDist_FreeKick | live | m | Distance of the target of a free kick from the ball.
baseMfTargetLineWidth | live | m | Depth of the midfield line.
changeDefenceNumberFromSituation | live | switch | A defender far up the pitch is not counted to the back line, which is then filled and widened anew.
changeWidthRate | live | share | How much shorter the way across must become for two neighbours to swap after a run. Higher: rarer swaps.
checkReturnDistX | live | m | Swap back only with the ball farther than this along.
checkReturnDistZ | live | m | The same across.
checkReturnDist | live | m | The same for the whole distance.
closePenetrateZRate | live | percent | Wide men come inwards near the opponents' goal.
closeRate_DF_FW_Retreat | live | percent | Place of the midfield with the ball deep in the own half.
closeRate_DF_FW | live | percent | Place of the midfield between back line and forwards.
closeRate_MF_adjustX_stratagy_defensive | live | percent | Taken off at low attack levels when the ball has come past.
closeRate_MF_adjustX | live | percent | Taken off when the ball has come past the midfield.
cornerkickDefenceMFWidth | live | percent | Height of the midfield when defending a corner.
coverLimitXRate | live | divisor | How far the back line may drop to cover: the gap to the midfield divided by this. Higher: less.
defenceFormationTest1 | live | switch | Off at stock: every man keeps the place of the formation, squeezed as a whole.
defenceFormationTest2 | live | switch | Teams with fluid formations mirror the opponents' places.
dfAdjustZCheckLenMax | live | m | See "Places within a line".
dfAdjustZCheckLenMin | live | m | See there.
dfAdjustZCheckWidthMax | live | m | See there.
dfAdjustZCheckWidthMin | live | m | See there.
dfAdjustZRateMax | live | percent | Higher: the nearest defender leaves his place farther towards the ball's height.
dfAdjustZ | live | switch | See there.
dfForceAverageZ | live | switch | Equal distances in the back line.
dfGroupRate | live | share | How much of the formation's depth within the back line is kept. 0: flat.
dfLineAdjust* | dead | | No reader found.
dfLineBack | dead | | No reader found.
dfLineCenterAdjustMax | live | m | See "Back line without the ball". More negative: higher line.
dfLineCenterAdjustMin | live | m | See there. More negative: the line leaves its deepest place earlier.
dfLineCloseRate | live | share | Width left when the line has closed up. Lower: tighter.
dfLineRate_goalKick | live | share | The same as `dfLineRate` at a short goal kick.
dfLineRate | live | share | Attacking: half of this share of `lengthOf` is taken off. Higher: defenders come up.
dfLineWidth_* | live | m | Half the width of a line of so many men; `_Corner` at the opponents' corner.
dfLine | live | 0 to 20 | First value of the line in the one mode in which it is set by hand. Not the height in open play.
diffRestartX_* | live | m | Ball's distance from the goal line between which the closing at a free kick grows.
forceDashDistDefence | live | m | Longer ways are sprinted. Lower: more sprints, tighter shape.
forceDashDistOffence | live | m | The same with the ball.
freeKickAdjustRateX_MF | live | share | Place of the midfield at the own free kick. 1: up with the forwards.
fwGroupRate | live | share | How much of the formation's depth within the forward line is kept, with the ball. Without it the exe takes 1.
gklAdjustRateX | live | percent | Long goal kick: the men move along by this much to the target.
gklBaseX | live | m | Long goal kick: target along.
gklBaseZRate | live | share | Long goal kick: target across.
gklSupportRate | live | percent | Long goal kick: how far the nearest man goes to it.
gklWidthZ | live | m | Long goal kick: width of the team.
gksWidthZ | live | m | Short goal kick: width of the team.
isUseDashSituation | live | switch | Men may sprint back when the ball is behind the line and they are 10 m or more away (`14095CB90`).
jogMfLineScore | live | score | Defenders in line with the rest go one pace slower below this. Higher: more often.
keepDfTargetLineX | live | switch | `marginTargetLineX` is scaled by the situation.
kickoffDfLineX | live | m | Back line at the own kick-off.
lastLineCloseMaxRate | live | share | How much the back line closes up as the ball comes near it.
lengthDf_Retreat | live | m | Length of the block for All-out Defence.
lengthDf_SuperRetreat | live | m | Length of the block at the lowest attack levels.
lengthDf | live | m | Length of the block without the ball.
lengthOf | live | m | Length of the block with the ball.
limitBesideWidth_df | live | m | Largest gap between neighbours in the back line.
limitBesideWidth | live | m | The same in the other lines.
lineControl | live | switch | Allows the jogging of `jogMfLineScore`.
marginPredictionFrameAdjust | void | steps | Multiplied by 0.
marginPredictionFrameBase | live | steps | Time in hand a receiver keeps before he slows down. Only with `slowDownPassFrame`.
marginSide | live | m | Distance to the touchline, plus the exe's 10 or 5.
marginTargetLineX | live | m | The back line stays this far behind the ball. More negative: deeper with the ball near.
margin_restartX | live | m | Free kick: distance past the ball.
matchUpContinueRate_FW_MF | live | percent | Forwards stay a line of their own this much longer when the ball comes back (`1405CFFE0`).
matchUpContinueRate | live | percent | The same for the midfield.
maxCloseXRate_FreeKick | live | percent | How much the team closes up along at a free kick.
mfAdjustMaxRateX | live | share | How far the midfield's rear edge drops with the ball wide. 1 and more: as far as `minDistMF_DF` allows.
mfGroupRate | live | share | How much of the formation's depth within the midfield is kept. 0: flat.
mfLineScore_adjustMax | live | score | Up to this line score the back line moves up in full. What the score measures was not worked out (`1405F80C0`). Higher: more often.
mfLineRate | live | share | With the ball: place of the midfield. 0: on the back line.
minDistMF_DF_stratagy_defensive | live | m | Least distance to the back line at low attack levels.
minDistMF_DF | live | m | Least distance of midfield and back line.
minDistMF_FW | live | m | Least distance of midfield and forwards, with the ball.
minWidth* | live | m | Least gap between neighbours; `_GoalKick` at a goal kick, `_stratagy_defensive` at low attack levels.
numericalRelationDefenceLine | live | switch | The back line has no more men than the opponents have near it, plus one (`1405CD220`).
offenceZposiAdjustDist | live | m | See "With the ball: across".
offenceZposiAdjust | live | switch | See there.
onPassCourse | live | switch | Midfielders shift into the line between ball and an opponent (`1406847C0`; what it does in detail was not worked out).
pushUpSideBack | live | switch | The full backs go up with the attack (`14067ECC0`).
returnControlSide | live | switch | Swapping places back at all.
setPlayDeclineRate | live | 1/s | How fast the shape of the dead ball fades. Lower: lasts longer.
setplayToInplayHeight* | live | share | The same by the height of the ball while a kick comes down.
sideCloseRate | live | percent | How far the men away from the ball come inwards.
sideClose | live | switch | That they do at all.
slowDownDefenceLine | live | switch | Men within 20 m of the ball or in line go one pace slower (`1409546F0`).
slowDownFw | live | switch | Forwards behind the last line go one pace slower (`140954960`).
slowDownPassFrame | live | switch | A man with time in hand slows down.
spaceCoverRate | live | share | How far a midfielder leaves his place to fill a gap.
speedUpTargetLine | live | switch | One or two paces faster when he is farther from the own goal than his line (`140954F40`).
supportDist_FreeKick | live | m | Distance of the nearest helper at a free kick.
throwinWidthZ | live | m | Width of the team at the own throw-in.
xposiRateCustom | live | switch | Off at stock. On: the forwards go up slowly first and fast at the end, instead of the other way round.
* | dead | | No reader found.
@end

## Worth measuring

`lastLineCloseMaxRate` 0.34 against 0.8 (goals from crosses and from the middle). `forceDashDistDefence` 10 against 5 (stamina at the end, shots against).
