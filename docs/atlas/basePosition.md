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

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `adjustAngle_FreeKickSupport` | f32, degrees | +0x0 | +0x8 | live | `1405F7580` | Side step of the nearest helper at a free kick. |
| `adjustBackOF` | f32, m | +0x4 | +0xc | live | `1405FB6F0` | Attacking: how deep the ball must be for the forwards to be at their deepest. Higher: they come back sooner. |
| `adjustCloseRate_stratagy_defensive` | f32, percent | +0x8 | +0x10 | live | `1405FA990` | Midfield part added at low attack levels. Negative: deeper. |
| `adjustCloseZRate_FreeKick` | f32, percent | +0xc | +0x14 | live | `1405F7090` | Added to the closing towards the ball's side at a free kick. |
| `adjustDefenceLine_ForeCheck` | f32, m | +0x10 | +0x18 | live | `1405F9EB0` | Frontline Pressure: shift of both ball limits. More negative: higher line. |
| `adjustDefenceLine_Retreat` | f32, m | +0x14 | +0x1c | live | `1405F9EB0` | The same for All-out Defence. |
| `adjustDefenceLine_strategy_defensive` | f32, m | +0x18 | +0x20 | live | `1405F9EB0` | Taken off the limits at low attack levels. |
| `adjustDefenceLine_strategy_levelup` | f32, m | +0x1c | +0x24 | live | `1405F9EB0` | Added to the limits in one state of the team. More negative: higher line. |
| `adjustDfLineWidth_GoalKick` | f32, m | +0x20 | +0x28 | live | `140688300` | Taken off half the width at a goal kick. |
| `adjustDiv` | f32, number | +0x28 | +0x30 | live | `1405CF310`, `1405EFBD0` | Divides the depth between midfield and back line: by the result the back line moves up (`1405EFBD0`), and men are counted to it (`1405CF310`). Higher: less of both. |
| `adjustFrontOF` | f32, m | +0x30 | +0x38 | live | `1405FB6F0` | Attacking: where the ball must be for the forwards to be fully up. More negative: sooner. |
| `adjustGapDfLineAction` | bool, switch | +0x3c | +0x44 | live | `140956C30` | The two centre backs keep to one line: the one who is behind the other comes up, the one in front drops (`140950B10`, `140950890`). |
| `adjustGapDfLine` | u32, switch | +0x38 | +0x40 | live | `1409589F0` | The same by a change of pace, from 3 m of gap (`140950E20`). It also works at one place where the switch is not asked for. |
| `adjustMoveEnemySide` | u32, switch | +0x40 | +0x48 | live | `1409589F0` | Men on their way forwards slow down when they are already ahead of the ball, or go faster when needed (`1409510D0`). |
| `adjustReturnDist` | f32, m | +0x44 | +0x4c | live | `1405CC6F0` | Hysteresis for swapping places back. |
| `adjustSetplay` | bool, switch | +0x48 | +0x50 | live | `1405F4AF0` | Places for dead balls. Off: the shape of open play. |
| `adjustSlideMoveSpeed` | bool, switch | +0x54 | +0x5c | live | `1409589F0` | One pace faster for a way across of more than 8 m (`140954470`). |
| `adjustSpaceCoverRate` | f32, share | +0x58 | +0x60 | live | `140686190`, `140687310` | Added to `spaceCoverRate` with the ball far away. |
| `adjustSupportDist_FreeKick` | f32, m | +0x5c | +0x64 | live | `1405F7580` | Added to the helper's distance at a free kick in the own half. |
| `adjustX_FreeKick` | f32, m | +0x70 | +0x78 | live | `1405F95A0` | Distance from the goal line kept by the target of a free kick. |
| `adjustXCompactFW` | f32, m | +0x64 | +0x6c | live | `1405F9EB0` | How much each step of Compactness shortens the block. |
| `adjustZCompact` | f32, m | +0x74 | +0x7c | live | `14063F230` | How much Compactness narrows (above 5.5) or widens a line. |
| `adjustZ_FreeKick` | f32, m | +0x84 | +0x8c | live | `1405F95A0` | Shift across of the target of a free kick. |
| `backOffsideLine` | u32, switch | +0x90 | +0x98 | live | `140958D00` | A man in an offside place hurries back (`1405BC950`). |
| `ballSideOpen` | u32, switch | +0x98 | +0xa0 | live | `14067B640` | The across placement of the ball's side at all (`14067D6D0`). |
| `baseCloseZRate_FreeKick` | f32, percent | +0x9c | +0xa4 | live | `1405F7090` | Closing towards the ball's side at a free kick, the kicker's team. |
| `baseDist_FreeKick` | f32, m | +0xa0 | +0xa8 | live | `1405F95A0` | Distance of the target of a free kick from the ball. |
| `baseMfTargetLineWidth` | f32, m | +0xa4 | +0xac | live | `1405FA990` | Depth of the midfield line. |
| `changeDefenceNumberFromSituation` | bool, switch | +0xa8 | +0xb0 | live | `140687A80` | A defender far up the pitch is not counted to the back line, which is then filled and widened anew. |
| `changeWidthRate` | f32, share | +0xac | +0xb4 | live | `140685800` | How much shorter the way across must become for two neighbours to swap after a run. Higher: rarer swaps. |
| `checkReturnDistX` | f32, m | +0xbc | +0xc4 | live | `1405CC6F0` | Swap back only with the ball farther than this along. |
| `checkReturnDistZ` | f32, m | +0xc0 | +0xc8 | live | `1405CC6F0` | The same across. |
| `checkReturnDist` | f32, m | +0xb8 | +0xc0 | live | `1405CC6F0` | The same for the whole distance. |
| `closePenetrateZRate` | f32, percent | +0xc8 | +0xd0 | live | `140680980` | Wide men come inwards near the opponents' goal. |
| `closeRate_DF_FW_Retreat` | f32, percent | +0xd0 | +0xd8 | live | `1405FA990` | Place of the midfield with the ball deep in the own half. |
| `closeRate_DF_FW` | f32, percent | +0xcc | +0xd4 | live | `1405FA990` | Place of the midfield between back line and forwards. |
| `closeRate_MF_adjustX_stratagy_defensive` | f32, percent | +0xd8 | +0xe0 | live | `1405FA990` | Taken off at low attack levels when the ball has come past. |
| `closeRate_MF_adjustX` | f32, percent | +0xd4 | +0xdc | live | `1405FA990` | Taken off when the ball has come past the midfield. |
| `cornerkickDefenceMFWidth` | f32, percent | +0xf0 | +0xf8 | live | `1405FB2D0` | Height of the midfield when defending a corner. |
| `coverLimitXRate` | f32, divisor | +0xf4 | +0xfc | live | `1405F4F50` | How far the back line may drop to cover: the gap to the midfield divided by this. Higher: less. |
| `defenceFormationTest1` | bool, switch | +0x100 | +0x108 | live | `1405CD0F0`, `140682770`, `140688300` | Off at stock: every man keeps the place of the formation, squeezed as a whole. |
| `defenceFormationTest2` | bool, switch | +0x101 | +0x109 | live | `1405CD0F0`, `1405FA990`, `140682770`, `140688300` | Teams with fluid formations mirror the opponents' places. |
| `dfAdjustZCheckLenMax` | f32, m | +0x104 | +0x10c | live | `140682770` | See "Places within a line". |
| `dfAdjustZCheckLenMin` | f32, m | +0x108 | +0x110 | live | `140682770` | See there. |
| `dfAdjustZCheckWidthMax` | f32, m | +0x10c | +0x114 | live | `140682770` | See there. |
| `dfAdjustZCheckWidthMin` | f32, m | +0x110 | +0x118 | live | `140682770` | See there. |
| `dfAdjustZRateMax` | f32, percent | +0x114 | +0x11c | live | `140682770` | Higher: the nearest defender leaves his place farther towards the ball's height. |
| `dfAdjustZ` | bool, switch | +0x102 | +0x10a | live | `140682770` | See there. |
| `dfForceAverageZ` | bool, switch | +0x12e | +0x136 | live | `140682770` | Equal distances in the back line. |
| `dfGroupRate` | f32, share | +0x130 | +0x138 | live | `1405FA990`, `1405FB2D0` | How much of the formation's depth within the back line is kept. 0: flat. |
| `dfLineAdjustMax` | f32 | +0x138 | +0x140 | no reader found | - | No reader found. |
| `dfLineAdjustMin` | f32 | +0x13c | +0x144 | no reader found | - | as the row above |
| `dfLineBack` | f32 | +0x140 | +0x148 | no reader found | - | No reader found. |
| `dfLineCenterAdjustMax` | f32, m | +0x144 | +0x14c | live | `1405F9EB0` | See "Back line without the ball". More negative: higher line. |
| `dfLineCenterAdjustMin` | f32, m | +0x148 | +0x150 | live | `1405F9EB0` | See there. More negative: the line leaves its deepest place earlier. |
| `dfLineCloseRate` | f32, share | +0x14c | +0x154 | live | `140688300` | Width left when the line has closed up. Lower: tighter. |
| `dfLineRate_goalKick` | f32, share | +0x154 | +0x15c | live | `1405FB6F0` | The same as `dfLineRate` at a short goal kick. |
| `dfLineRate` | f32, share | +0x150 | +0x158 | live | `1405FB6F0` | Attacking: half of this share of `lengthOf` is taken off. Higher: defenders come up. |
| `dfLineWidth_3` | f32, m | +0x158 | +0x160 | live | `140688300` | Half the width of a line of so many men; `_Corner` at the opponents' corner. |
| `dfLineWidth_4` | f32, m | +0x15c | +0x164 | live | `140688300` | as the row above |
| `dfLineWidth_5` | f32, m | +0x160 | +0x168 | live | `140688300` | as the row above |
| `dfLineWidth_Corner` | f32, m | +0x164 | +0x16c | live | `140688300` | as the row above |
| `dfLine` | u32, 0 to 20 | +0x134 | +0x13c | live | `1405EC600` | First value of the line in the one mode in which it is set by hand. Not the height in open play. |
| `diffRestartX_End` | f32, m | +0x174 | +0x17c | live | `1405F0C00` | Ball's distance from the goal line between which the closing at a free kick grows. |
| `diffRestartX_Start` | f32, m | +0x178 | +0x180 | live | `1405F0C00` | as the row above |
| `forceDashDistDefence` | f32, m | +0x17c | +0x184 | live | `1405C0630` | Longer ways are sprinted. Lower: more sprints, tighter shape. |
| `forceDashDistOffence` | f32, m | +0x180 | +0x188 | live | `1405C0630` | The same with the ball. |
| `freeKickAdjustRateX_MF` | f32, share | +0x18c | +0x194 | live | `1405FB2D0` | Place of the midfield at the own free kick. 1: up with the forwards. |
| `fwGroupRate` | f32, share | +0x1a8 | +0x1b0 | live | `1405FB2D0` | How much of the formation's depth within the forward line is kept, with the ball. Without it the exe takes 1. |
| `gklAdjustRateX` | f32, percent | +0x1ac | +0x1b4 | live | `1405F3530` | Long goal kick: the men move along by this much to the target. |
| `gklBaseX` | f32, m | +0x1bc | +0x1c4 | live | `1405F3530`, `1405F95A0` | Long goal kick: target along. |
| `gklBaseZRate` | f32, share | +0x1c0 | +0x1c8 | live | `1405F3530`, `1405F95A0` | Long goal kick: target across. |
| `gklSupportRate` | f32, percent | +0x1c8 | +0x1d0 | live | `1405F3530` | Long goal kick: how far the nearest man goes to it. |
| `gklWidthZ` | f32, m | +0x1cc | +0x1d4 | live | `140680980` | Long goal kick: width of the team. |
| `gksWidthZ` | f32, m | +0x1f8 | +0x200 | live | `140680980` | Short goal kick: width of the team. |
| `isUseDashSituation` | bool, switch | +0x200 | +0x208 | live | `14095CB90` | Men may sprint back when the ball is behind the line and they are 10 m or more away (`14095CB90`). |
| `jogMfLineScore` | f32, score | +0x204 | +0x20c | live | `140952E10` | Defenders in line with the rest go one pace slower below this. Higher: more often. |
| `keepDfTargetLineX` | u32, switch | +0x208 | +0x210 | live | `1405F9EB0` | `marginTargetLineX` is scaled by the situation. |
| `kickoffDfLineX` | f32, m | +0x20c | +0x214 | live | `1405FB6F0` | Back line at the own kick-off. |
| `lastLineCloseMaxRate` | f32, share | +0x210 | +0x218 | live | `140688300` | How much the back line closes up as the ball comes near it. |
| `lengthDf_Retreat` | f32, m | +0x218 | +0x220 | live | `1405F9EB0` | Length of the block for All-out Defence. |
| `lengthDf_SuperRetreat` | f32, m | +0x21c | +0x224 | live | `1405F9EB0` | Length of the block at the lowest attack levels. |
| `lengthDf` | f32, m | +0x214 | +0x21c | live | `1405F9EB0` | Length of the block without the ball. |
| `lengthOf` | f32, m | +0x220 | +0x228 | live | `1405FB6F0`, `140680980` | Length of the block with the ball. |
| `limitBesideWidth_df` | f32, m | +0x228 | +0x230 | live | `140683DB0` | Largest gap between neighbours in the back line. |
| `limitBesideWidth` | f32, m | +0x224 | +0x22c | live | `140683DB0` | The same in the other lines. |
| `lineControl` | u32, switch | +0x22c | +0x234 | live | `1409589F0` | Allows the jogging of `jogMfLineScore`. |
| `marginPredictionFrameAdjust` | u32, steps | +0x234 | +0x23c | read, result unused | `1405BD6D0` | Multiplied by 0. |
| `marginPredictionFrameBase` | u32, steps | +0x238 | +0x240 | live | `1405BD6D0` | Time in hand a receiver keeps before he slows down. Only with `slowDownPassFrame`. |
| `marginSide` | f32, m | +0x23c | +0x244 | live | `140680980` | Distance to the touchline, plus the exe's 10 or 5. |
| `marginTargetLineX` | f32, m | +0x240 | +0x248 | live | `1405F9EB0` | The back line stays this far behind the ball. More negative: deeper with the ball near. |
| `margin_restartX` | f32, m | +0x244 | +0x24c | live | `1405F95A0` | Free kick: distance past the ball. |
| `matchUpContinueRate_FW_MF` | f32, percent | +0x24c | +0x254 | live | `1405CFFE0` | Forwards stay a line of their own this much longer when the ball comes back (`1405CFFE0`). |
| `matchUpContinueRate` | f32, percent | +0x248 | +0x250 | live | `1405CFFE0` | The same for the midfield. |
| `maxCloseXRate_FreeKick` | f32, percent | +0x250 | +0x258 | live | `1405F0C00` | How much the team closes up along at a free kick. |
| `mfAdjustMaxRateX` | f32, share | +0x258 | +0x260 | live | `1405FA990` | How far the midfield's rear edge drops with the ball wide. 1 and more: as far as `minDistMF_DF` allows. |
| `mfGroupRate` | f32, share | +0x25c | +0x264 | live | `1405FA990`, `1405FB2D0` | How much of the formation's depth within the midfield is kept. 0: flat. |
| `mfLineScore_adjustMax` | f32, score | +0x264 | +0x26c | live | `1405EFBD0` | Up to this line score the back line moves up in full. What the score measures was not worked out (`1405F80C0`). Higher: more often. |
| `mfLineRate` | f32, share | +0x260 | +0x268 | live | `1405FB2D0` | With the ball: place of the midfield. 0: on the back line. |
| `minDistMF_DF_stratagy_defensive` | f32, m | +0x274 | +0x27c | live | `1405FA990` | Least distance to the back line at low attack levels. |
| `minDistMF_DF` | f32, m | +0x270 | +0x278 | live | `1405FA990`, `1405FB2D0` | Least distance of midfield and back line. |
| `minDistMF_FW` | f32, m | +0x278 | +0x280 | live | `1405FB2D0` | Least distance of midfield and forwards, with the ball. |
| `minWidth` | f32, m | +0x27c | +0x284 | live | `140688300` | Least gap between neighbours; `_GoalKick` at a goal kick, `_stratagy_defensive` at low attack levels. |
| `minWidth_GoalKick` | f32, m | +0x280 | +0x288 | live | `140688300` | as the row above |
| `minWidth_stratagy_defensive` | f32, m | +0x284 | +0x28c | live | `140688300` | as the row above |
| `numericalRelationDefenceLine` | bool, switch | +0x28c | +0x294 | live | `1405CF310` | The back line has no more men than the opponents have near it, plus one (`1405CD220`). |
| `offenceZposiAdjustDist` | f32, m | +0x29c | +0x2a4 | live | `14067D6D0` | See "With the ball: across". |
| `offenceZposiAdjust` | bool, switch | +0x298 | +0x2a0 | live | `14067D6D0` | See there. |
| `onPassCourse` | bool, switch | +0x2a0 | +0x2a8 | live | `140681FF0` | Midfielders shift into the line between ball and an opponent (`1406847C0`; what it does in detail was not worked out). |
| `pushUpSideBack` | u32, switch | +0x2bc | +0x2c4 | live | `14067B640` | The full backs go up with the attack (`14067ECC0`). |
| `returnControlSide` | bool, switch | +0x2c4 | +0x2cc | live | `1405CE4F0` | Swapping places back at all. |
| `setPlayDeclineRate` | f32, 1/s | +0x2c8 | +0x2d0 | live | `14051D510` | How fast the shape of the dead ball fades. Lower: lasts longer. |
| `setplayToInplayHeightMax` | f32, share | +0x2cc | +0x2d4 | live | `14051D510` | The same by the height of the ball while a kick comes down. |
| `setplayToInplayHeightMin` | f32, share | +0x2d0 | +0x2d8 | live | `14051D510` | as the row above |
| `sideCloseRate` | f32, percent | +0x2dc | +0x2e4 | live | `14067BC10` | How far the men away from the ball come inwards. |
| `sideClose` | u32, switch | +0x2d8 | +0x2e0 | live | `14067B640` | That they do at all. |
| `slowDownDefenceLine` | u32, switch | +0x300 | +0x308 | live | `140958D00` | Men within 20 m of the ball or in line go one pace slower (`1409546F0`). |
| `slowDownFw` | bool, switch | +0x304 | +0x30c | live | `1409589F0` | Forwards behind the last line go one pace slower (`140954960`). |
| `slowDownPassFrame` | u32, switch | +0x30c | +0x314 | live | `1405C0630`, `1409589F0` | A man with time in hand slows down. |
| `spaceCoverRate` | f32, share | +0x310 | +0x318 | live | `140686190`, `140687310` | How far a midfielder leaves his place to fill a gap. |
| `speedUpTargetLine` | u32, switch | +0x31c | +0x324 | live | `140958D00` | One or two paces faster when he is farther from the own goal than his line (`140954F40`). |
| `supportDist_FreeKick` | f32, m | +0x320 | +0x328 | live | `1405F7580` | Distance of the nearest helper at a free kick. |
| `throwinWidthZ` | f32, m | +0x33c | +0x344 | live | `140680980` | Width of the team at the own throw-in. |
| `xposiRateCustom` | bool, switch | +0x35c | +0x364 | live | `1405FB6F0` | Off at stock. On: the forwards go up slowly first and fast at the end, instead of the other way round. |
| `adjustDistX_Throwin_CB` | f32 | +0x24 | +0x2c | no reader found | - | No reader found. |
| `adjustEnemyZ` | u32 | +0x2c | +0x34 | no reader found | - | as the row above |
| `adjustFwLine` | f32 | +0x34 | +0x3c | no reader found | - | as the row above |
| `adjustSideZ` | f32 | +0x4c | +0x54 | no reader found | - | as the row above |
| `adjustSideZ_concept_side` | f32 | +0x50 | +0x58 | no reader found | - | as the row above |
| `adjustWidth_strategy_defensive` | f32 | +0x60 | +0x68 | no reader found | - | as the row above |
| `adjustXFromAttackAwareness3` | f32 | +0x68 | +0x70 | no reader found | - | as the row above |
| `adjustXFromAttackAwareness4` | f32 | +0x6c | +0x74 | no reader found | - | as the row above |
| `adjustZMinCompact` | f32 | +0x78 | +0x80 | no reader found | - | as the row above |
| `adjustZOneSideCut` | f32 | +0x7c | +0x84 | no reader found | - | as the row above |
| `adjustZRate_cover` | f32 | +0x80 | +0x88 | no reader found | - | as the row above |
| `attackLevel` | u32 | +0x88 | +0x90 | no reader found | - | as the row above |
| `attackLevelAdjustX` | f32 | +0x8c | +0x94 | no reader found | - | as the row above |
| `ballSideMaxRate_stratagy_defensive` | f32 | +0x94 | +0x9c | no reader found | - | as the row above |
| `checkAdjustDist` | f32 | +0xb0 | +0xb8 | no reader found | - | as the row above |
| `checkBaseDist` | f32 | +0xb4 | +0xbc | no reader found | - | as the row above |
| `checkZRate_cover` | f32 | +0xc4 | +0xcc | no reader found | - | as the row above |
| `closeSideZRate` | f32 | +0xdc | +0xe4 | no reader found | - | as the row above |
| `closeZRateThrowin` | f32 | +0xe0 | +0xe8 | no reader found | - | as the row above |
| `cornerKickOffencePlayerNumber` | u32 | +0xe4 | +0xec | no reader found | - | as the row above |
| `cornerKickType` | u32 | +0xe8 | +0xf0 | no reader found | - | as the row above |
| `cornerkickDefenceMFSide` | f32 | +0xec | +0xf4 | no reader found | - | as the row above |
| `coverRateZ` | f32 | +0xf8 | +0x100 | no reader found | - | as the row above |
| `defenceCompact` | u32 | +0xfc | +0x104 | no reader found | - | as the row above |
| `dfAttackWidthBack` | f32 | +0x118 | +0x120 | no reader found | - | as the row above |
| `dfAttackWidthForce` | bool | +0x11c | +0x124 | no reader found | - | as the row above |
| `dfAttackWidthFront` | f32 | +0x120 | +0x128 | no reader found | - | as the row above |
| `dfAttackWidthMarginBack` | f32 | +0x124 | +0x12c | no reader found | - | as the row above |
| `dfAttackWidthMarginFront` | f32 | +0x128 | +0x130 | no reader found | - | as the row above |
| `dfCoverAdjustX` | bool | +0x12c | +0x134 | no reader found | - | as the row above |
| `dfCoverEnable` | bool | +0x12d | +0x135 | no reader found | - | as the row above |
| `dfUserPositionAdjustEnable` | bool | +0x168 | +0x170 | no reader found | - | as the row above |
| `dfUserPositionAdjustRate` | f32 | +0x16c | +0x174 | no reader found | - | as the row above |
| `dfUserPositionAdjustTime` | u32 | +0x170 | +0x178 | no reader found | - | as the row above |
| `forceJogDist` | f32 | +0x184 | +0x18c | no reader found | - | as the row above |
| `forceWalkDist` | f32 | +0x188 | +0x190 | no reader found | - | as the row above |
| `freeKickAdjustRateZ` | f32 | +0x190 | +0x198 | no reader found | - | as the row above |
| `freeKickAdjustRateZ_FW` | f32 | +0x194 | +0x19c | no reader found | - | as the row above |
| `freekickAttackAddNum` | u32 | +0x198 | +0x1a0 | no reader found | - | as the row above |
| `freekickAttackForce0` | u32 | +0x19c | +0x1a4 | no reader found | - | as the row above |
| `freekickAttackForce1` | u32 | +0x1a0 | +0x1a8 | no reader found | - | as the row above |
| `freekickAttackForce2` | u32 | +0x1a4 | +0x1ac | no reader found | - | as the row above |
| `gklAdjustRateZ_DF` | f32 | +0x1b0 | +0x1b8 | no reader found | - | as the row above |
| `gklAdjustRateZ_FW` | f32 | +0x1b4 | +0x1bc | no reader found | - | as the row above |
| `gklAdjustRateZ_MF` | f32 | +0x1b8 | +0x1c0 | no reader found | - | as the row above |
| `gklDefenceBackRate` | f32 | +0x1c4 | +0x1cc | no reader found | - | as the row above |
| `gksAdjustRateX` | f32 | +0x1d0 | +0x1d8 | no reader found | - | as the row above |
| `gksAdjustRateZ_DF` | f32 | +0x1d4 | +0x1dc | no reader found | - | as the row above |
| `gksAdjustRateZ_FW` | f32 | +0x1d8 | +0x1e0 | no reader found | - | as the row above |
| `gksAdjustRateZ_MF` | f32 | +0x1dc | +0x1e4 | no reader found | - | as the row above |
| `gksBaseX` | f32 | +0x1e0 | +0x1e8 | no reader found | - | as the row above |
| `gksBaseZRate` | f32 | +0x1e4 | +0x1ec | no reader found | - | as the row above |
| `gksDefenceBackRate` | f32 | +0x1e8 | +0x1f0 | no reader found | - | as the row above |
| `gksHalfLineRateX_SB` | f32 | +0x1ec | +0x1f4 | no reader found | - | as the row above |
| `gksPenaltyLineRateX_DF` | f32 | +0x1f0 | +0x1f8 | no reader found | - | as the row above |
| `gksSideLineRateZ_SB` | f32 | +0x1f4 | +0x1fc | no reader found | - | as the row above |
| `isAdverse` | u32 | +0x1fc | +0x204 | no reader found | - | as the row above |
| `lowerConnectionParam` | f32 | +0x230 | +0x238 | no reader found | - | as the row above |
| `maxWaitTime` | f32 | +0x254 | +0x25c | no reader found | - | as the row above |
| `mfPushUpRate` | f32 | +0x268 | +0x270 | no reader found | - | as the row above |
| `mfPushUpRate_offencive` | f32 | +0x26c | +0x274 | no reader found | - | as the row above |
| `moveStartDist` | f32 | +0x288 | +0x290 | no reader found | - | as the row above |
| `offenceWideLength` | f32 | +0x290 | +0x298 | no reader found | - | as the row above |
| `offenceWideLength_concept_side` | f32 | +0x294 | +0x29c | no reader found | - | as the row above |
| `openSideAdjustZRate` | f32 | +0x2a4 | +0x2ac | no reader found | - | as the row above |
| `player_count_backDistX` | f32 | +0x2a8 | +0x2b0 | no reader found | - | as the row above |
| `player_count_frontDistX` | f32 | +0x2ac | +0x2b4 | no reader found | - | as the row above |
| `player_count_height` | f32 | +0x2b0 | +0x2b8 | no reader found | - | as the row above |
| `pressRate` | f32 | +0x2b4 | +0x2bc | no reader found | - | as the row above |
| `pushUpSide` | u32 | +0x2b8 | +0x2c0 | no reader found | - | as the row above |
| `rangeX_Throwin_CB` | f32 | +0x2c0 | +0x2c8 | no reader found | - | as the row above |
| `sideBackPushUpRate` | f32 | +0x2d4 | +0x2dc | no reader found | - | as the row above |
| `slide` | bool | +0x2e0 | +0x2e8 | no reader found | - | as the row above |
| `slideDistMax` | f32 | +0x2e4 | +0x2ec | no reader found | - | as the row above |
| `slideDistMin` | f32 | +0x2e8 | +0x2f0 | no reader found | - | as the row above |
| `slideJudgeWidthBase` | f32 | +0x2ec | +0x2f4 | no reader found | - | as the row above |
| `slideJudgeWidthMargin` | f32 | +0x2f0 | +0x2f8 | no reader found | - | as the row above |
| `slideKind` | u32 | +0x2f4 | +0x2fc | no reader found | - | as the row above |
| `slideWidth` | f32 | +0x2f8 | +0x300 | no reader found | - | as the row above |
| `slowDownArrivalFrame` | u32 | +0x2fc | +0x304 | no reader found | - | as the row above |
| `slowDownMySide` | u32 | +0x308 | +0x310 | no reader found | - | as the row above |
| `speedDownRunDist` | f32 | +0x314 | +0x31c | no reader found | - | as the row above |
| `speedUpRunDist` | f32 | +0x318 | +0x320 | no reader found | - | as the row above |
| `targetLineXVariation` | f32 | +0x324 | +0x32c | no reader found | - | as the row above |
| `targetLineZVariation` | f32 | +0x328 | +0x330 | no reader found | - | as the row above |
| `teamToGroupAdjustEnable` | bool | +0x32c | +0x334 | no reader found | - | as the row above |
| `teamToGroupAdjustEnd` | f32 | +0x330 | +0x338 | no reader found | - | as the row above |
| `teamToGroupAdjustStart` | f32 | +0x334 | +0x33c | no reader found | - | as the row above |
| `throwinLengthDf` | f32 | +0x338 | +0x340 | no reader found | - | as the row above |
| `transitionOpenZ` | u32 | +0x340 | +0x348 | no reader found | - | as the row above |
| `transitionPriorityX` | u32 | +0x344 | +0x34c | no reader found | - | as the row above |
| `transitionSec` | u32 | +0x348 | +0x350 | no reader found | - | as the row above |
| `transitionSmooth` | u32 | +0x34c | +0x354 | no reader found | - | as the row above |
| `upperConnectionParam` | f32 | +0x350 | +0x358 | no reader found | - | as the row above |
| `walkMfLineScore` | f32 | +0x354 | +0x35c | no reader found | - | as the row above |
| `wideRate` | f32 | +0x358 | +0x360 | no reader found | - | as the row above |

## Worth measuring

`lastLineCloseMaxRate` 0.34 against 0.8 (goals from crosses and from the middle). `forceDashDistDefence` 10 against 5 (stamina at the end, shots against).
