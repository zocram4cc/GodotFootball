# spaceRun.o (constant_team.bin)

**What it governs.** The runs into open space, of three kinds: the **chance** run behind the last line, the **counter** run after the ball is won, and the **second line** run from midfield. Who may start, and how good the space must be.

**The strongest knobs**

1. `chanceScore`: how good a space must be for a run behind the line.
2. `checkScore`: the same for the second line.
3. `checkInterceptScore`: how much risk of an interception a runner accepts.
4. `checkCount`: how many opponents may stand in the way of a second line run.
5. `supportTime`: how long a midfielder must have supported before he runs.

**Traps**

- Every value has a twin `..._good`, and it is **not for better players**. It counts for a man whose playing style fits the run: **Goal Poacher** for the chance run (Hole Player too, near the line), **Hole Player** for the other two. In a counter-attack
  the second line and the counter run use it for everybody.
- A **higher** score means **fewer** runs: it is a least value. At stock the fitting styles need less (85 against 100) and so run more.
- 23 values do nothing: nine have no reader, and 14 more are copied and then never used: `angleDiff_second`, `searchCount`, `checkZ`, `checkMoveAngle`, `checkSpaceRunCount`, `checkPlayPointDist` and
  `checkBodyAngle`, seven names with their twins.
- `checkLastLineDist_chance` has a twin without a reader: the chance run uses the plain value for all.

## The calculation

### Is the space good enough, `140602600`, `14059BA60`, `140594470`

For a man on the chance run, over the places along the last line:

```
the place's score (space and lane, 0 to about 100, from the exe)   >=   chanceScore
an opponent's chance to cut out the ball                            <   checkInterceptScore            on every lane tried
the nearest opponents leave him                                         checkFreeDist   on the way
margin before the last line = checkMarginDist + up to 2 m for a man far from it;   0 or less in some states of the team
```

In words: `chanceScore` 100 lets only the best gaps through; with 60 the forwards run all the time, mostly in vain and offside.

### May he start, chance run `140606CD0`, counter `14060AB00`

```
chance:    he is less than checkLastLineDist_chance behind the last line       (a little more in some orders)
counter:   he is not more than checkPlayPointDistX ahead of the ball,  and at least checkOffsideLineDistX_counter on side
```

### Second line, `14060EBF0`, `14060C390`

```
he has supported for at least supportTime seconds
not more than checkBackDist_second behind the ball,  within checkZ_second across and checkBallDist_second (+ 4 m in one case) of it
closer than checkOffsideLineDistX to the last line's height
at most checkCount opponents in a sector of checkAngleWidthSector ahead of him, 30 m deep
then: a space with a score of at least checkScore, looked for in checkAreaNum lanes to either side
```

In words: the runs from midfield start only near the ball and with a free lane. Higher `checkCount` and `checkAreaNum`, lower `checkScore` and `supportTime`: more late runs into the box, more holes behind.

### Switches

| field | on |
|---|---|
| `backwardCurve` | he may bend his run backwards first to stay on side (`1409A6E20`, `1409A8E90`) |
| `createPassCourse` | a man in the shadow of an opponent moves out of it to open the lane, at most every few seconds (`1409AACC0`) |
| `defenceGap` | with the ball at least 10 m ahead or behind he drifts into the gap between two defenders (`1409A28D0`) |
| `inOut` | the run may go from the inside to the outside when he is 5 m or more to the side of the ball (`1409A3470`) |
| `roundTest` | a man near the line but not the foremost may run around it (`140605570`) |
| `vitalSupportPrior` | a place that a better placed team-mate needs is left to him (`140664EE0`) |

## Fields

@fields
angleDiff_chance* | dead | | No reader found.
angleDiff_second* | void | degrees | Copied, never used.
backwardCurve | live | switch | See the table.
chanceScore | live | score | Least score of the space for a chance run. Higher: fewer, better runs.
chanceScore_good | live | score | The same for a Goal Poacher, or a Hole Player near the line.
checkAngleWidthSector* | live | degrees | Width of the sector ahead that must be free. Higher: fewer second line runs.
checkAreaNum* | live | number | Lanes looked at to either side. Higher: finds a space more often.
checkBackDist_second* | live | m | How far behind the ball he may start.
checkBallDist_chance* | dead | | No reader found.
checkBallDist_counter* | dead | | No reader found.
checkBallDist_second* | live | m | How far from the ball he may start.
checkBodyAngle* | void | degrees | Copied, never used.
checkCount* | live | men | Opponents allowed in the sector. Higher: runs into crowds.
checkFreeDist* | live | m | How far his way must be from opponents (`140664EE0`). Higher: fewer runs.
checkInterceptScore* | live | score | Highest risk of an interception accepted. Higher: more, riskier runs.
checkLastLineDist_chance | live | m | Farthest place behind the last line from which a chance run starts. Higher: deeper men run too.
checkLastLineDist_chance_good | dead | | No reader found.
checkMarginDist* | live | m | How far in front of the last line the target lies. Higher: safer from offside, less behind the defence (`140596AA0`).
checkMoveAngle* | void | degrees | Copied, never used.
checkOffsideLineDistX | live | m | Second line: how near the last line's height he must be.
checkOffsideLineDistX_good | live | m | The same for a Hole Player.
checkOffsideLineDistX_counter* | live | m | Counter run: how far on side he must be at the start.
checkPlayPointDist | void | m | Copied, never used.
checkPlayPointDist_good | void | m | Copied, never used.
checkPlayPointDistX* | live | m | Counter run: how far ahead of the ball he may be. Higher: men far up join in.
checkScore* | live | score | Least score of the space for a second line run.
checkSpaceRunCount* | void | men | Copied, never used.
checkZ_counter* | dead | | No reader found.
checkZ_second* | live | m | How far across from the ball he may start.
checkZ | void | m | Copied, never used.
checkZ_good | void | m | Copied, never used.
createPassCourse | live | switch | See the table.
defenceGap | live | switch | See the table.
inOut | live | switch | See the table.
roundTest | live | switch | See the table.
searchCount* | void | number | Copied, never used.
supportTime* | live | s | How long he must have supported first. Lower: earlier runs.
vitalSupportPrior | live | switch | See the table.
@end

## Worth measuring

`chanceScore` 102 and `_good` 88 against 60 and 60 (runs behind the line, offsides per match). `supportTime` 4 against 1.
