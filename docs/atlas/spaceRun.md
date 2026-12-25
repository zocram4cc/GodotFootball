# spaceRun.o (constant_team.bin)

**What it governs.** The runs into open space, of three kinds: the **chance** run behind the last line, the **counter** run after the ball is won, and the **second line** run from midfield. Who may start, and how good the space must be.

**The strongest knobs**

1. `chanceScore`: how good a space must be for a run behind the line.
2. `checkScore`: the same for the second line.
3. `checkInterceptScore`: whether a lane that an opponent can reach still counts as open.
4. `checkCount`: how many opponents may stand in the way of a second line run.
5. `supportTime`: how long a midfielder must have supported before he runs.

**Traps**

- Every value has a twin `..._good`, and it is **not for better players**. It counts for a man whose playing style fits the run: **Goal Poacher** for the chance run (Hole Player too, near the line), **Hole Player** for the other two. In a counter-attack
  the second line and the counter run use it for everybody.
- A **higher** score means **fewer** runs: it is a least value. At stock the fitting styles need less (85 against 100) and so run more.
- `checkInterceptScore` is no score. It is a **distance in metres**: how far from the lane an opponent must stand to count as able to cut it out. Above some 30 nobody counts.
- `chanceScore` is kept in one byte: 256 is 0 again.
- 23 values do nothing: nine have no reader, and 14 more are copied and then never used: `angleDiff_second`, `searchCount`, `checkZ`, `checkMoveAngle`, `checkSpaceRunCount`, `checkPlayPointDist` and
  `checkBodyAngle`, seven names with their twins.
- `checkLastLineDist_chance` has a twin without a reader: the chance run uses the plain value for all.

## The calculation

### Is the space good enough, `140602600`, `14059BA60`, `140594470`

For a man on the chance run, over the places along the last line:

```
the place's score (0 to 100, from the exe; more only for a place beside an open team-mate)   >=   chanceScore
the lane from the ball to 14 m behind the place is open: at one of five points nobody who could get there in time stands checkInterceptScore m or more from it
     a forward close to the penalty area may then start even if the places next to it are bad                                                  140594470, 140592FD0
if an opponent can reach the lane: the place is not farther than checkFreeDist from the ball                                                  140664EE0
margin before the last line = checkMarginDist + up to 2 m for a man far from it;   half of it in calm play, 0 for some styles                  140596AA0
```

In words: `chanceScore` 100 lets only the best gaps through; with 60 the forwards run far more often, into worse gaps. `checkFreeDist` is how long a risky pass may be: higher means more runs.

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

## For the patch

| field | now | instead |
|---|---|---|
| `chanceScore` 102 | The scores of the places end at 100, so by this search an ordinary forward starts only beside an open team-mate or in the cases the exe lets through. Goal Poachers (88) are hardly affected. Seen in code; the measurement is under way. | 100 for "only the best gaps", 90 for more. |
| `checkInterceptScore` 97, `_good` 105 | Every lane counts as open: men start behind the line even if the pass can be cut out. | 0 for runs only into open lanes; 3 to 5 for a little courage. |
| `checkFreeDist` 30, `_good` 35 | Runs for passes 3 m longer than stock. | |
| `checkMarginDist` 6, `_good` 11 | The run aims at a point 6 to 11 m before the line's back, twice the stock value: fewer offsides, less space won. | |
| `checkCount` 2, `checkAreaNum` 3 / 5, `checkAngleWidthSector` 40 / 69 | The second line looks at more lanes and bears more opponents in the way, in a wider sector. The two pull against each other. | |

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `angleDiff_chance` | f32 | +0x0 | +0x8 | no reader found | - | No reader found. |
| `angleDiff_chance_good` | f32 | +0x4 | +0xc | no reader found | - | as the row above |
| `angleDiff_second` | f32, degrees | +0x8 | +0x10 | read, result unused | `140612660` | Copied, never used. |
| `angleDiff_second_good` | f32, degrees | +0xc | +0x14 | read, result unused | `140612660` | as the row above |
| `backwardCurve` | bool, switch | +0x10 | +0x18 | live | `1409A6E20`, `1409A8E90` | See the table. |
| `chanceScore` | u32, score | +0x14 | +0x1c | live | `140602600` | Least score of the space for a chance run. Higher: fewer, better runs. |
| `chanceScore_good` | u32, score | +0x18 | +0x20 | live | `140602600` | The same for a Goal Poacher, or a Hole Player near the line. |
| `checkAngleWidthSector` | f32, degrees | +0x1c | +0x24 | live | `140612660` | Width of the sector ahead that must be free. Higher: fewer second line runs. |
| `checkAngleWidthSector_good` | f32, degrees | +0x20 | +0x28 | live | `140612660` | as the row above |
| `checkAreaNum` | u32, number | +0x24 | +0x2c | live | `140612660` | Lanes looked at to either side. Higher: finds a space more often. |
| `checkAreaNum_good` | u32, number | +0x28 | +0x30 | live | `140612660` | as the row above |
| `checkBackDist_second` | f32, m | +0x2c | +0x34 | live | `140612660` | How far behind the ball he may start. |
| `checkBackDist_second_good` | f32, m | +0x30 | +0x38 | live | `140612660` | as the row above |
| `checkBallDist_chance` | f32 | +0x34 | +0x3c | no reader found | - | No reader found. |
| `checkBallDist_chance_good` | f32 | +0x38 | +0x40 | no reader found | - | as the row above |
| `checkBallDist_counter` | f32 | +0x3c | +0x44 | no reader found | - | No reader found. |
| `checkBallDist_counter_good` | f32 | +0x40 | +0x48 | no reader found | - | as the row above |
| `checkBallDist_second` | f32, m | +0x44 | +0x4c | live | `140612660` | How far from the ball he may start. |
| `checkBallDist_second_good` | f32, m | +0x48 | +0x50 | live | `140612660` | as the row above |
| `checkBodyAngle` | f32, degrees | +0x4c | +0x54 | read, result unused | `1405ACA50` | Copied, never used. |
| `checkBodyAngle_good` | f32, degrees | +0x50 | +0x58 | read, result unused | `1405ACA50` | as the row above |
| `checkCount` | u32, men | +0x54 | +0x5c | live | `140612660` | Opponents allowed in the sector. Higher: runs into crowds. |
| `checkCount_good` | u32, men | +0x58 | +0x60 | live | `140612660` | as the row above |
| `checkFreeDist` | f32, m | +0x5c | +0x64 | live | `1405ACA50` | Longest way from the ball to the place when an opponent can reach the lane. Higher: more runs for long balls. |
| `checkFreeDist_good` | f32, m | +0x60 | +0x68 | live | `1405ACA50` | as the row above |
| `checkInterceptScore` | f32, m | +0x64 | +0x6c | live | `1405ACA50` | See above. 0: only opponents who cannot get there leave a lane open. Above 30: every lane counts as open, more forwards start near the box. |
| `checkInterceptScore_good` | f32, m | +0x68 | +0x70 | live | `1405ACA50` | as the row above |
| `checkLastLineDist_chance` | f32, m | +0x6c | +0x74 | live | `140606CD0` | Farthest place behind the last line from which a chance run starts. Higher: deeper men run too. |
| `checkLastLineDist_chance_good` | f32 | +0x70 | +0x78 | no reader found | - | No reader found. |
| `checkMarginDist` | f32, m | +0x74 | +0x7c | live | `1405ACA50` | How far in front of the last line the target lies. Higher: safer from offside, less behind the defence (`140596AA0`). |
| `checkMarginDist_good` | f32, m | +0x78 | +0x80 | live | `1405ACA50` | as the row above |
| `checkMoveAngle` | f32, degrees | +0x7c | +0x84 | read, result unused | `1405ACA50` | Copied, never used. |
| `checkMoveAngle_good` | f32, degrees | +0x80 | +0x88 | read, result unused | `1405ACA50` | as the row above |
| `checkOffsideLineDistX` | f32, m | +0x84 | +0x8c | live | `140612660` | Second line: how near the last line's height he must be. |
| `checkOffsideLineDistX_good` | f32, m | +0x90 | +0x98 | live | `140612660` | The same for a Hole Player. |
| `checkOffsideLineDistX_counter` | f32, m | +0x88 | +0x90 | live | `14060AB00` | Counter run: how far on side he must be at the start. |
| `checkOffsideLineDistX_counter_good` | f32, m | +0x8c | +0x94 | live | `14060AB00` | as the row above |
| `checkPlayPointDist` | f32, m | +0x94 | +0x9c | read, result unused | `1405ACA50` | Copied, never used. |
| `checkPlayPointDist_good` | f32, m | +0xa0 | +0xa8 | read, result unused | `1405ACA50` | Copied, never used. |
| `checkPlayPointDistX` | f32, m | +0x98 | +0xa0 | live | `14060AB00` | Counter run: how far ahead of the ball he may be. Higher: men far up join in. |
| `checkPlayPointDistX_good` | f32, m | +0x9c | +0xa4 | live | `14060AB00` | as the row above |
| `checkScore` | u32, score | +0xa4 | +0xac | live | `140612660` | Least score of the space for a second line run. |
| `checkScore_good` | u32, score | +0xa8 | +0xb0 | live | `140612660` | as the row above |
| `checkSpaceRunCount` | u32, men | +0xac | +0xb4 | read, result unused | `1405ACA50` | Copied, never used. |
| `checkSpaceRunCount_good` | u32, men | +0xb0 | +0xb8 | read, result unused | `1405ACA50` | as the row above |
| `checkZ_counter` | f32 | +0xb8 | +0xc0 | no reader found | - | No reader found. |
| `checkZ_counter_good` | f32 | +0xbc | +0xc4 | no reader found | - | as the row above |
| `checkZ_second` | f32, m | +0xc4 | +0xcc | live | `140612660` | How far across from the ball he may start. |
| `checkZ_second_good` | f32, m | +0xc8 | +0xd0 | live | `140612660` | as the row above |
| `checkZ` | f32, m | +0xb4 | +0xbc | read, result unused | `1405ACA50` | Copied, never used. |
| `checkZ_good` | f32, m | +0xc0 | +0xc8 | read, result unused | `1405ACA50` | Copied, never used. |
| `createPassCourse` | bool, switch | +0xcc | +0xd4 | live | `1409AACC0` | See the table. |
| `defenceGap` | bool, switch | +0xcd | +0xd5 | live | `1409A28D0` | See the table. |
| `inOut` | bool, switch | +0xce | +0xd6 | live | `1409A3470` | See the table. |
| `roundTest` | bool, switch | +0xcf | +0xd7 | live | `140605570` | See the table. |
| `searchCount` | u32, number | +0xd0 | +0xd8 | read, result unused | `1405ACA50` | Copied, never used. |
| `searchCount_good` | u32, number | +0xd4 | +0xdc | read, result unused | `1405ACA50` | as the row above |
| `supportTime` | u32, s | +0xd8 | +0xe0 | live | `140612660` | How long he must have supported first. Lower: earlier runs. |
| `supportTime_good` | u32, s | +0xdc | +0xe4 | live | `140612660` | as the row above |
| `vitalSupportPrior` | bool, switch | +0xe0 | +0xe8 | live | `140664EE0` | See the table. |

## Worth measuring

`chanceScore` 102 and `_good` 88 against 60 and 60 (runs behind the line, offsides per match). `supportTime` 4 against 1.
