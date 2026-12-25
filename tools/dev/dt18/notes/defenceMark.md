# defenceMark.o (constant_team.bin)

**What it governs.** Marking: which opponents need a man, when a marker leaves his opponent to another, and how fast he runs to his place. **How close** he then stands is not here: that is in the exe.

**The strongest knobs**

1. `checkRearOffenceDist` and `needMarkAngleBase`: up to how far from the last line an opponent is marked at all.
2. `remainMarkXLimit` and `remainMarkZLimit`: how far a marker follows out of his zone.
3. `distDash`, `distRun`, `distJog`: when he sprints, runs or jogs to his place.
4. `needMarkOverLastLineDist`: when a man behind the last line is still taken.

**Traps**

- 45 of the 77 values have no reader: all of `zoneMark...`, `markContinue...`, `approachRateMax...`, `...Margin`, `..._course`, `checkZone...` and more.
- The distance to the marked man is **2 m near the own goal and 6 m far up the pitch**, plus 2 m with one of the pressing settings (docs/re/pes-re-defensive-shape.md 14.3, `140623750`). Nothing in dt18 changes it.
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
the old marker stays while   his man is within remainMarkXLimit in depth and remainMarkZLimit across of the marker's zone,
                             or within checkBackFollowDist of him (a human's man), at most checkBackFollowRemainDist
two markers exchange men     when their ways cross:  5 m - adjustCrossDistTeamWork * clamp((50 - fit) / 40) of room is asked for
                             not within noCrossCheckDist of the last line, for a last line that has 3 men
handed over                  to a man who stands better by releaseCheckTargetAngle, seen from the ball to the goal
```

In words: small limits are zonal marking, large ones man to man.

### How fast he goes, `14096CC90`

```
way to his place > distDash (2 m less at a free kick): sprint;    > distRun: run;    > distJog: jog;    else walk
```

In words: lower values make markers more lively and tire them.

## Fields

@fields
addAngleKickOff | live | degrees | Extra angle in the first 15 s of a half.
adjustContinueDistTeamWork | live | m | Extra depth behind the last line for a pair that fits badly together.
adjustCrossDistTeamWork | live | m | How much sooner a badly fitting pair may exchange men.
adjustDistBoxToBox | live | m | Handed on with the Box-to-Box limits: extra room when his marker is looked for.
checkBackFollowDist | live | m | A human's marker keeps his man within this distance.
checkBackFollowDist_BoxToBox | live | m | The same for a Box-to-Box marker against the man on the ball.
checkBackFollowRemainDist | live | m | Longest way a marker goes back with his man.
checkBackFollowRemainDist_BoxToBox | live | m | The same for a Box-to-Box marker against the man on the ball.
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
remainMarkZLimit | live | m | How far across he follows.
remainMarkZLimit_BoxToBox | live | m | The same for a Box-to-Box marker against the man on the ball.
reverseSideAddWideLimit | live | m | Extra width on the far side.
targetLineDistForLineUp | live | m | How near the back line's height a man must be to be taken over by it.
useCoverMoveSpeed | live | switch | On: covering men get their speed from the cover's own rule when that is higher (`14096DFC0`).
* | dead | | No reader found.
@end

## Worth measuring

`remainMarkXLimit` 12 and `remainMarkZLimit` 13.5 against 25 and 25 (mean distance marker to man). `checkRearOffenceDist` 21 against 40.
