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

@fields
addAngleKickOff | live | degrees | Extra angle in the first 15 s of a half.
adjustContinueDistTeamWork | live | m | Extra depth behind the last line for a pair that fits badly together.
adjustCrossDistTeamWork | live | m | How much sooner a badly fitting pair may exchange men.
adjustDistBoxToBox | void | m | Copied, never used.
checkBackFollowDist | live | m | A human's marker keeps his man within this distance.
checkBackFollowDist_BoxToBox | live | m | The same for a Box-to-Box marker against the man on the ball.
checkBackFollowRemainDist | void | m | Copied, never used.
checkBackFollowRemainDist_BoxToBox | void | m | Copied, never used.
checkCenterPlayZPosRemain | live | m | With the ball this much inside the goal area's width a marker leaves a man who pulls him to the side.
checkRearOffenceDist | live | m | Distance from the last line up to which everybody is marked. Higher: marking begins higher up.
checkRearOffenceDistFar | live | m | From here on the angle decides.
checkReverseSideXDist | live | m | How near the last line the far side counts too.
continueAddAngleLimit | live | degrees | Extra angle for a man marked before.
continueAddStartLine | live | m | Extra depth for a man marked before.
continueAddWideLimit | live | m | Extra width for a man marked before.
distDash | live | m | From here on he sprints to his place.
distJog | live | m | From here on he jogs.
distRun | live | m | From here on he runs.
keepDistForGap | live | m | While the ball will move less than this in the next steps, a man in front of the line is not taken over.
needMarkAngleBase | live | degrees | Half width of the sector between ball and goal in which men are marked far up.
needMarkDistGKShort | live | m | At a short goal kick: opponents this near the ball are marked.
needMarkOverLastLineDist | live | m | How far behind the last line a man is still taken. Higher: fewer free runners when the offside trap fails.
noCrossCheckDist | live | m | See above.
preLastDistForGap | live | m | See above.
releaseCheckTargetAngle | live | degrees | How much better placed the other must be. Higher: men are handed over more easily.
remainMarkXLimit | live | m | How far in depth he follows. Higher: man to man.
remainMarkXLimit_BoxToBox | live | m | The same for a Box-to-Box marker against the man on the ball.
remainMarkZLimit | void | m | Copied, never used.
remainMarkZLimit_BoxToBox | void | m | Copied, never used.
reverseSideAddWideLimit | live | m | Extra width on the far side.
targetLineDistForLineUp | live | m | How near the back line's height a man must be to be taken over by it.
useCoverMoveSpeed | live | switch | On: covering men get their speed from the cover's own rule when that is higher (`14096DFC0`).
* | dead | | No reader found.
@end

## Worth measuring

`remainMarkXLimit` 12 against 30 (mean distance marker to man), `remainMarkZLimit` 13.5 against 1: the code says the same match. `checkRearOffenceDist` 21 against 40.
