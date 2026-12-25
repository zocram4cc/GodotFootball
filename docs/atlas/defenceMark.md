# defenceMark.o (constant_team.bin)

**What it governs.** Marking: which opponents need a man, when a marker leaves his opponent to another, and how fast he runs to his place. **How close** he then stands is not here: that is in the exe.

**The strongest knobs**

1. `checkRearOffenceDist` and `needMarkAngleBase`: up to how far from the last line an opponent is marked at all.
2. `remainMarkXLimit`: how far up and down the pitch a marker follows out of his zone.
3. `distDash`, `distRun`, `distJog`: when he sprints, runs or jogs to his place.
4. `needMarkOverLastLineDist`: when a man behind the last line is still taken.

**Traps**

- 45 of the 77 values have no reader: all of `zoneMark...`, `markContinue...`, `approachRateMax...`, `...Margin`, `..._course`, `checkZone...` and more.
- The distance to the marked man is **2 m near the own goal and 6 m far up the pitch**, plus 2 m with one of the pressing settings (docs/re/pes-re-defensive-shape.md 14.3, `140623750`). Nothing in dt18 changes it.
- `remainMarkZLimit`, `checkBackFollowRemainDist` and `adjustDistBoxToBox` (and their `_BoxToBox` twins) are **fetched and then not used**: `140533BC0` copies four values,
  the function that gets them, `140528380`, reads only the first, `remainMarkXLimit`. How far a marker follows **across** the pitch cannot be set here.
- `..._BoxToBox` needs two things at once: the marker has the playing style **Box-to-Box**, and his man is **on the ball** or about to be. In all other cases the plain values hold.
- Many values are added to one another. `continueAdd...` only counts for an opponent who was marked a moment ago; that is what keeps markers from changing all the time.

## The calculation

### Who needs a marker, `1405325E0`, `14052D350`

Each step, for each opponent from the most advanced one back, where he will be in 0.1 s:

```
sideways window = 2 * (half the penalty area's width + 4 m)
                  + continueAddWideLimit if marked before,   + reverseSideAddWideLimit within checkReverseSideXDist of the last line and the ball on the other side
farther than checkRearOffenceDist from the last line, and not marked before:   left alone when he stands in front of the line of the ball
    farther than checkRearOffenceDistFar:   left alone when he is more than  needMarkAngleBase (+ addAngleKickOff in the first 15 s, + continueAddAngleLimit)
                                            off the way from ball to goal
behind the last line:   within needMarkOverLastLineDist (+ up to adjustContinueDistTeamWork for a badly fitting pair, see [defence](defence.md)) he still needs one;  beyond it: offside, left alone
the man before the last:  left alone from preLastDistForGap on, if a team-mate of his already ties the line
```

In words: near the own goal everybody in a wide window gets a man; farther up only those between ball and goal do.

### Keeping and changing the marker, `140533BC0`, `14052F720`, `140528380`, `1405276C0`, `140527140`, `14052DD90`

```
the old marker stays while   his man is not deeper beyond the marker's zone than  L
    L = remainMarkXLimit * 1.5  (* 3 for a midfielder in a team told to press with three at the back, * 0.5 in one state of the team)
        + 2 to 20 m in the exe:  for a man marked before, near the own area, in the first moments after the ball changed sides
                             or within checkBackFollowDist of him (a human's man)
two markers exchange men     when their ways cross:  5 m - adjustCrossDistTeamWork * clamp((50 - fit) / 40) of room is asked for
                             not within noCrossCheckDist of the last line, for a last line that has 3 men
handed over                  to a man who stands better by releaseCheckTargetAngle, seen from the ball to the goal
```

In words: a small limit is zonal marking, a large one man to man. Since the exe adds up to 20 m in quick moments, even 0 does not give pure zones.

### How fast he goes, `14096CC90`

```
way to his place > distDash (2 m less at a free kick): sprint;    > distRun: run;    > distJog: jog;    else walk
```

In words: lower values make markers more lively and tire them.

## For the patch

Worked out from the code with the installed values. What it changes over a whole match is known only where this page says *measured*.

| installed | what the code makes of it | other values |
|---|---|---|
| `remainMarkXLimit` 12 | A marker follows two metres farther up and down the pitch. Since the exe adds up to 20 m in quick moments, it is seen only in calm play. | 30 for man to man, 5 for zones. |
| `releaseCheckTargetAngle` 40, `continueAddAngleLimit` 26.5 | Men are handed over more easily, but a man once marked is kept a little longer. The two partly cancel out. |  |
| `addAngleKickOff` 50 | In the first 15 s of each half marking is wider. |  |
| `remainMarkZLimit` and `_BoxToBox`, `checkBackFollowRemainDist`, `adjustDistBoxToBox` | **Nothing**: copied and never looked at. | How far a marker follows across cannot be set. |
| `distDash` 8, `distRun` 3.55 | He sprints to his man only from 8 m on instead of 6: saves legs, comes later. |  |

More than half of the changed values have no reader.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `addAngleKickOff` | f32, degrees | +0x0 | +0x8 | live | `1405325E0` | Extra angle in the first 15 s of a half. |
| `adjustContinueDistTeamWork` | f32, m | +0xc | +0x14 | live | `14052D350` | Extra depth behind the last line for a pair that fits badly together. |
| `adjustCrossDistTeamWork` | f32, m | +0x10 | +0x18 | live | `1405276C0` | How much sooner a badly fitting pair may exchange men. |
| `adjustDistBoxToBox` | f32, m | +0x14 | +0x1c | read, result unused | `140533BC0` | Copied, never used. |
| `checkBackFollowDist` | f32, m | +0x30 | +0x38 | live | `14052F720` | A human's marker keeps his man within this distance. |
| `checkBackFollowDist_BoxToBox` | f32, m | +0x34 | +0x3c | live | `14052F720` | The same for a Box-to-Box marker against the man on the ball. |
| `checkBackFollowRemainDist` | f32, m | +0x38 | +0x40 | read, result unused | `140533BC0` | Copied, never used. |
| `checkBackFollowRemainDist_BoxToBox` | f32, m | +0x3c | +0x44 | read, result unused | `140533BC0` | Copied, never used. |
| `checkCenterPlayZPosRemain` | u32, m | +0x50 | +0x58 | live | `140528380` | With the ball this much inside the goal area's width a marker leaves a man who pulls him to the side. |
| `checkRearOffenceDist` | u32, m | +0x58 | +0x60 | live | `1405325E0` | Distance from the last line up to which everybody is marked. Higher: marking begins higher up. |
| `checkRearOffenceDistFar` | u32, m | +0x5c | +0x64 | live | `1405325E0` | From here on the angle decides. |
| `checkReverseSideXDist` | u32, m | +0x60 | +0x68 | live | `1405325E0` | How near the last line the far side counts too. |
| `continueAddAngleLimit` | f32, degrees | +0x70 | +0x78 | live | `1405325E0` | Extra angle for a man marked before. |
| `continueAddStartLine` | u32, m | +0x74 | +0x7c | live | `1405325E0` | Extra depth for a man marked before. |
| `continueAddWideLimit` | u32, m | +0x78 | +0x80 | live | `1405325E0` | Extra width for a man marked before. |
| `distDash` | f32, m | +0x84 | +0x8c | live | `14096CC90` | From here on he sprints to his place. |
| `distJog` | f32, m | +0x90 | +0x98 | live | `14096CC90` | From here on he jogs. |
| `distRun` | f32, m | +0x9c | +0xa4 | live | `14096CC90` | From here on he runs. |
| `keepDistForGap` | f32, m | +0xac | +0xb4 | live | `14052D350` | While the ball will move less than this in the next steps, a man in front of the line is not taken over. |
| `needMarkAngleBase` | f32, degrees | +0xc0 | +0xc8 | live | `1405325E0` | Half width of the sector between ball and goal in which men are marked far up. |
| `needMarkDistGKShort` | f32, m | +0xc4 | +0xcc | live | `14052C8B0` | At a short goal kick: opponents this near the ball are marked. |
| `needMarkOverLastLineDist` | f32, m | +0xc8 | +0xd0 | live | `14052D350` | How far behind the last line a man is still taken. Higher: fewer free runners when the offside trap fails. |
| `noCrossCheckDist` | u32, m | +0xcc | +0xd4 | live | `140527140` | See above. |
| `preLastDistForGap` | f32, m | +0xd0 | +0xd8 | live | `14052D350` | See above. |
| `releaseCheckTargetAngle` | f32, degrees | +0xd8 | +0xe0 | live | `14052DD90` | How much better placed the other must be. Higher: men are handed over more easily. |
| `remainMarkXLimit` | f32, m | +0xec | +0xf4 | live | `140533BC0` | How far in depth he follows. Higher: man to man. |
| `remainMarkXLimit_BoxToBox` | f32, m | +0xf0 | +0xf8 | live | `140533BC0` | The same for a Box-to-Box marker against the man on the ball. |
| `remainMarkZLimit` | f32, m | +0xf4 | +0xfc | read, result unused | `140533BC0` | Copied, never used. |
| `remainMarkZLimit_BoxToBox` | f32, m | +0xf8 | +0x100 | read, result unused | `140533BC0` | Copied, never used. |
| `reverseSideAddWideLimit` | u32, m | +0xfc | +0x104 | live | `1405325E0` | Extra width on the far side. |
| `targetLineDistForLineUp` | f32, m | +0x108 | +0x110 | live | `14052D350` | How near the back line's height a man must be to be taken over by it. |
| `useCoverMoveSpeed` | bool, switch | +0x114 | +0x11c | live | `14096DFC0` | On: covering men get their speed from the cover's own rule when that is higher (`14096DFC0`). |
| `addRemainMarkXDistDf` | u32 | +0x4 | +0xc | no reader found | - | No reader found. |
| `adjustApproachRateMax_inOffenceDir` | f32 | +0x8 | +0x10 | no reader found | - | as the row above |
| `approachRateMax` | f32 | +0x18 | +0x20 | no reader found | - | as the row above |
| `approachRateMax_buildUp` | f32 | +0x1c | +0x24 | no reader found | - | as the row above |
| `approachRateMax_side` | f32 | +0x20 | +0x28 | no reader found | - | as the row above |
| `backAngleLimitGoal` | u32 | +0x24 | +0x2c | no reader found | - | as the row above |
| `backAngleLimitSide` | u32 | +0x28 | +0x30 | no reader found | - | as the row above |
| `ballBackAngleForLineUp` | f32 | +0x2c | +0x34 | no reader found | - | as the row above |
| `checkBackFollowZoneDist` | f32 | +0x40 | +0x48 | no reader found | - | as the row above |
| `checkBackFollowZoneDist_BoxToBox` | f32 | +0x44 | +0x4c | no reader found | - | as the row above |
| `checkCenterPlayLastXDist` | u32 | +0x48 | +0x50 | no reader found | - | as the row above |
| `checkCenterPlayLastXDistRemain` | u32 | +0x4c | +0x54 | no reader found | - | as the row above |
| `checkFrontPlayPointDist` | f32 | +0x54 | +0x5c | no reader found | - | as the row above |
| `checkTargetGoalDist` | u32 | +0x64 | +0x6c | no reader found | - | as the row above |
| `checkZoneAreaRate` | f32 | +0x68 | +0x70 | no reader found | - | as the row above |
| `checkZoneAreaRate_BoxToBox` | f32 | +0x6c | +0x74 | no reader found | - | as the row above |
| `cornerKickTime` | u32 | +0x7c | +0x84 | no reader found | - | as the row above |
| `dfZZoneRange` | f32 | +0x80 | +0x88 | no reader found | - | as the row above |
| `distDashMargin` | f32 | +0x88 | +0x90 | no reader found | - | as the row above |
| `distDash_course` | f32 | +0x8c | +0x94 | no reader found | - | as the row above |
| `distJogMargin` | f32 | +0x94 | +0x9c | no reader found | - | as the row above |
| `distJog_course` | f32 | +0x98 | +0xa0 | no reader found | - | as the row above |
| `distRunMargin` | f32 | +0xa0 | +0xa8 | no reader found | - | as the row above |
| `distRun_course` | f32 | +0xa4 | +0xac | no reader found | - | as the row above |
| `gapDist` | f32 | +0xa8 | +0xb0 | no reader found | - | as the row above |
| `markContinueAddDistDF` | f32 | +0xb0 | +0xb8 | no reader found | - | as the row above |
| `markContinueDist` | f32 | +0xb4 | +0xbc | no reader found | - | as the row above |
| `markContinueDist_BoxToBox` | f32 | +0xb8 | +0xc0 | no reader found | - | as the row above |
| `mfZZoneRange` | u32 | +0xbc | +0xc4 | no reader found | - | as the row above |
| `predictionFrame` | u32 | +0xd4 | +0xdc | no reader found | - | as the row above |
| `releaseCheckTargetDfLineDist` | f32 | +0xdc | +0xe4 | no reader found | - | as the row above |
| `releaseCheckTargetMarkedAngle` | f32 | +0xe0 | +0xe8 | no reader found | - | as the row above |
| `releaseCheckTargetMarkedDist` | u32 | +0xe4 | +0xec | no reader found | - | as the row above |
| `releaseTargetDist` | u32 | +0xe8 | +0xf0 | no reader found | - | as the row above |
| `targetBallAngleForGap` | f32 | +0x100 | +0x108 | no reader found | - | as the row above |
| `targetLastDistForGap` | f32 | +0x104 | +0x10c | no reader found | - | as the row above |
| `targetPlayDistForLineUp` | f32 | +0x10c | +0x114 | no reader found | - | as the row above |
| `tmpCheckZoneMarkDist` | f32 | +0x110 | +0x118 | no reader found | - | as the row above |
| `zoneFrontXMf` | u32 | +0x118 | +0x120 | no reader found | - | as the row above |
| `zoneMarkXLimit` | f32 | +0x11c | +0x124 | no reader found | - | as the row above |
| `zoneMarkXLimit_BoxToBox` | f32 | +0x120 | +0x128 | no reader found | - | as the row above |
| `zoneMarkZLimit` | f32 | +0x124 | +0x12c | no reader found | - | as the row above |
| `zoneMarkZLimit_BoxToBox` | f32 | +0x128 | +0x130 | no reader found | - | as the row above |
| `zoneZRange` | f32 | +0x12c | +0x134 | no reader found | - | as the row above |
| `zoneZRangeAlone` | u32 | +0x130 | +0x138 | no reader found | - | as the row above |

## Worth measuring

`remainMarkXLimit` 12 against 30 (mean distance marker to man), `remainMarkZLimit` 13.5 against 1: the code says the same match. `checkRearOffenceDist` 21 against 40.
