# defenceCover.o (constant_team.bin)

**What it governs.** The triangle behind the man who goes at the carrier: where the two covering team-mates stand, how far and how wide, and who they are.

**The strongest knobs**

1. `coverDist` and `coverAdjustDist`: how far behind the first man the cover stands.
2. `coverDfAngle` and `coverAngle`: how wide the two stand when the first man is well placed.
3. `coverDfAngle2`: how narrow they stand when he is beaten.
4. `correctDist...` and `correctAngleWidth...`: what counts as well placed.
5. `baseAngleCutSide0` and `...1`: where the inner man goes when the ball is on the wing.

**Traps**

- `baseAngleCutSide0` and `baseAngleCutSide1` are **directions, one for each half of the pitch**, and must mirror each other about 270 degrees (straight back towards the own goal): stock 240 and 300. A pair
  that does not add up to 540 makes a team cover its left and its right differently. 152 and 240 is such a pair.
- The two sides change with the ends at half time, so the fault does not stay on one flank of the pitch.
- `...CutLongitudinal...`, `...OneSideCutRev`, `coverPenaltyAngle` and `futureFrame` have no reader.
- In the names "Df" is not a defender by position: it is the state near the own goal.

## The calculation

### Is the first man well placed, `140630150`

```
well placed = he, as he will be in a moment, is within correctDist0 of the ball and inside a sector of correctAngleWidth0 between ball and goal
              or within correctDist1 in the wider sector correctAngleWidth1
sectors are narrower by up to correctAdjustAngle when the ball is near the last line;   distances longer by up to adjustCorrectDist when it is out wide
```

In words: a first defender who stands between ball and goal closely enough counts as in the way.

### The two places, `14062F2B0`, `140631DE0`

```
f        = 0 at the own penalty area, 1 from 10 m in front of it on;   + adjustZRate * how far out to the side the ball is;   at most 1
distance = coverDist + coverAdjustDist * f          + 3 m against a high ball that flies towards the goal                    m
angle    = coverDfAngle + (coverAngle - coverDfAngle) * f     to either side of straight back, if the first man is well placed
           coverDfAngle2                                      if he is not
           + coverAdjustAngle * how far out to the side the ball is, for the man on the inside
straight back is turned towards the goal by adjustAngleRate percent when the ball is within about 10 m of the own area's line
sideways: + adjustZ m with a carrier who runs across at 11 to 16 km/h
never deeper than the line;  the second line keeps mfLimitRate percent of the way between the lines;  the third at most limitDistX_MfLine in front of its line
```

In words: a first man in the way frees the two others to stand wide and wait for the pass or the dribble past him; a beaten one pulls them together behind him to close the middle.

### The inner man when the ball is wide, `14062C5A0`

Only with the ball more than 14 m from the middle: his place is turned towards `baseAngleCutSide0` or `...1`, the more so the nearer the carrier is to the first man, and moved in by `adjustDistDelay`, but not
closer than `minCoverDist`. When the first man is not goal-side the exe uses 200 and 340 in place of these two.

### Who covers, `14062E240`, `1406309A0`

```
way from his place in the formation to the point,  less a bonus (2 m if he already covers, 2 to 4 m in good shape)   <  checkDistBaseToCover
way from where he is now                                                                                            <  checkDistTransToCover if he faces it, else 2 m
his line not more than diffTargetLineX  (diffContinueTargetLineX if he already covers) from the point's depth
nobody fits and isNearPlayerAssign:  the nearest man, except near the last line
```

In words: small limits leave places empty rather than drag a man out of his position; large ones pull the formation to the ball.

## For the patch

Worked out from the code with the installed values. What it changes over a whole match is known only where this page says *measured*.

| installed | what the code makes of it | other values |
|---|---|---|
| `baseAngleCutSide0` 152, `baseAngleCutSide1` 240 | The two directions must mirror each other around 270. These do not: on one half of the pitch the inner man covers steeply to the side, on the other nearly straight back. | For 30 degrees more to the side on both halves: 210 and 330. For the strong turn of the first value: 152 and 388, that is 28. |
| `coverAngle` 40, `coverDfAngle` 48, `correct...` a tenth lower | Slightly narrower cover all over. |  |
| `mfLimitRate` 90 | Midfielders cover nearly at the height of the first line. |  |
| `coverDist` 5, `minCoverDist` 4.5 | The second man stands half a metre farther back behind the first. |  |

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `adjustAngleOneSideCutRev` | f32 | +0x0 | +0x8 | no reader found | - | No reader found. |
| `adjustAngleRate` | f32, percent | +0x4 | +0xc | live | `14062CCF0`, `14062F2B0` | How far "back" turns towards the goal near the own area. 100: straight at the goal. |
| `adjustCorrectDist` | f32, m | +0x8 | +0x10 | live | `140630150` | Longer reach of "well placed" when the ball is wide. |
| `adjustDistDelay` | f32, m | +0xc | +0x14 | live | `14062C5A0` | The inner man comes this much closer with the ball wide. 0 at stock. |
| `adjustDistOneSideCutRev` | f32 | +0x10 | +0x18 | no reader found | - | No reader found. |
| `adjustZ` | f32, m | +0x14 | +0x1c | live | `140631DE0` | Shift with a carrier running across. Higher: the cover runs along earlier. |
| `adjustZRate` | f32, 0 to 1 | +0x18 | +0x20 | live | `14062EDC0` | How much a wide ball counts as "far from the goal". |
| `baseAngleCutLongitudinal0` | f32 | +0x1c | +0x24 | no reader found | - | No reader found. |
| `baseAngleCutLongitudinal1` | f32 | +0x20 | +0x28 | no reader found | - | as the row above |
| `baseAngleCutSide0` | f32, degrees | +0x24 | +0x2c | live | `14062C5A0` | Direction for the inner man on one half. 270 is straight back. See the traps. |
| `baseAngleCutSide1` | f32, degrees | +0x28 | +0x30 | live | `14062C5A0` | The same on the other half. 540 minus the first. |
| `baseAngleOneSideCutRev` | f32 | +0x2c | +0x34 | no reader found | - | No reader found. |
| `checkDistBaseToCover` | f32, m | +0x30 | +0x38 | live | `14062E240` | How far a man may leave his place in the formation to cover. Higher: always covered, worse shape. |
| `checkDistTransToCover` | f32, m | +0x34 | +0x3c | live | `14062E240` | How far away he may be at the moment. |
| `correctAdjustAngle` | f32, degrees | +0x38 | +0x40 | live | `140630150` | How much stricter "well placed" is near the last line. |
| `correctAngleWidth0` | f32, degrees | +0x3c | +0x44 | live | `140630150` | Width of the near sector. Higher: the first man counts as well placed more often, the cover stays wide. |
| `correctAngleWidth1` | f32, degrees | +0x40 | +0x48 | live | `140630150` | Width of the wider, shorter one. |
| `correctDist0` | f32, m | +0x44 | +0x4c | live | `140630150` | Reach of the near sector. |
| `correctDist1` | f32, m | +0x48 | +0x50 | live | `140630150` | Reach of the wider one. |
| `coverAdjustAngle` | f32, degrees | +0x4c | +0x54 | live | `14062F2B0` | Extra width of the inner man with the ball wide. |
| `coverAdjustDist` | f32, m | +0x50 | +0x58 | live | `14062F2B0`, `14062FE00` | Extra distance away from the own area. |
| `coverAngle` | f32, degrees | +0x54 | +0x5c | live | `14062F2B0` | Width far from the own area. Higher: more passing lanes closed, more room through the middle. |
| `coverDfAngle` | f32, degrees | +0x58 | +0x60 | live | `14062F2B0` | Width at the own area. |
| `coverDfAngle2` | f32, degrees | +0x5c | +0x64 | live | `14062CCF0`, `14062F2B0` | Width behind a beaten man. Lower: tighter behind him. Also the least angle a man already standing narrower is left at (`14062CCF0`). |
| `coverDist` | f32, m | +0x60 | +0x68 | live | `14062F2B0`, `14062FE00` | Distance behind the first man. Higher: safer against the dribble, later at the second ball. |
| `coverPenaltyAngle` | f32 | +0x64 | +0x6c | no reader found | - | No reader found. |
| `diffContinueTargetLineX` | f32, m | +0x68 | +0x70 | live | `14062E240` | As `diffTargetLineX`, for a man who already covers. |
| `diffTargetLineX` | f32, m | +0x6c | +0x74 | live | `14062E240` | How far his line may be from the point's depth. |
| `futureFrame` | u32 | +0x70 | +0x78 | no reader found | - | No reader found. |
| `isNearPlayerAssign` | bool, switch | +0x74 | +0x7c | live | `1406309A0` | On: rather the nearest man than nobody. |
| `limitDistX_MfLine` | f32, m | +0x78 | +0x80 | live | `140631DE0` | How far in front of the third line its men may cover. |
| `mfLimitRate` | f32, percent | +0x7c | +0x84 | live | `14062D790` | How near to the first line the second one's cover stays. Higher: midfielders cover higher up. |
| `minCoverDist` | f32, m | +0x80 | +0x88 | live | `14062C5A0` | Least distance of the inner man. |

## Worth measuring

`coverDist` 5 against 9 (dribbles past two men, shots from the middle). `baseAngleCutSide0/1` 152/240 against 240/300 (attacks and chances by flank).
