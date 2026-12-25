# defence.o (constant_team.bin)

**What it governs.** Not known. The names would point to: the one against one of a defender (`matchUp...`), the cutting of passing lanes (`courseCut...`) and the doubling up on a carrier (`...Sand...`). That is no evidence. **Of its 36 values we found a
reader for one**, `maxWaitTime`, and that one belongs to the covering of the back line.

**The strongest knob:** `maxWaitTime`.

**Trap.** This is the object with the most tuning in vain: 28 of its values differ from stock in the installed file that we looked at. By all our search knows, 27 of them do nothing.
`matchUpLimitDistDefensiveAwareness...` do not make Defensive Awareness count for more.

**How we searched.** The object is asked for by its number in one place of the exe, `140631B60`. The number is not computed anywhere, no other function gets the pointer handed on, and in the memory of a running match
nobody but the table itself holds it.

**What decides instead**, with numbers of the exe: the distance to a marked man (docs/re/pes-re-defensive-shape.md 14.3: 2 m near the own goal, 6 m far up the pitch), pressing (docs/re/pes-re-press-eval.md), the
tackle ([tackle](tackle.md)).

## The calculation

`140631B60`, once per step for the two men who cover the one who goes at the carrier:

```
a covering man is to be exchanged for another:   wait = maxWaitTime * clamp((50 - fit) / 40)       steps
fit = mean of a value from 0 to 99 of each of the two (140A61F40): worked out from the man, the team's manager and the position he plays
```

In words (that this is the game's Team Spirit or its kin is not proven): in a team that plays together well the cover changes hands at once; in one of strangers it takes up to `maxWaitTime` steps, during which nobody covers.

## For the patch

Worked out from the code with the installed values. What it changes over a whole match is known only where this page says *measured*.

| installed | what the code makes of it | other values |
|---|---|---|
| `maxWaitTime` 34.5 | A twelfth of a second longer until a badly fitting pair changes the cover. |  |

27 more changed values have no reader; that they change nothing was proven by a match with nonsense in them.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `maxWaitTime` | f32, steps | +0x84 | +0x8c | live | `140631B60` | Delay of a change of cover in a badly fitting team. Higher: holes open longer. Nothing for a fit of 50 and more. |
| `adjustDribbleWaitTimer` | f32 | +0x0 | +0x8 | no reader found | - | No reader found. |
| `adjustSandDist` | f32 | +0x4 | +0xc | no reader found | - | as the row above |
| `continueAdvantageDelay` | f32 | +0x8 | +0x10 | no reader found | - | as the row above |
| `continueAdvantagePress` | f32 | +0xc | +0x14 | no reader found | - | as the row above |
| `courseCutCheckRange` | f32 | +0x10 | +0x18 | no reader found | - | as the row above |
| `courseCutTargetDistFar` | f32 | +0x14 | +0x1c | no reader found | - | as the row above |
| `courseCutTargetDistNear` | f32 | +0x18 | +0x20 | no reader found | - | as the row above |
| `lowerConnectionParam` | f32 | +0x1c | +0x24 | no reader found | - | as the row above |
| `matchUpAdjustLineCheckDistDefensiveAwareness3` | f32 | +0x20 | +0x28 | no reader found | - | as the row above |
| `matchUpAdjustLineCheckDistDefensiveAwareness4` | f32 | +0x24 | +0x2c | no reader found | - | as the row above |
| `matchUpBackFollowAngle` | f32 | +0x28 | +0x30 | no reader found | - | as the row above |
| `matchUpBallFutureFrame` | u32 | +0x2c | +0x34 | no reader found | - | as the row above |
| `matchUpContinueAddBackFollowAngle` | f32 | +0x30 | +0x38 | no reader found | - | as the row above |
| `matchUpContinueAddBallDist` | f32 | +0x34 | +0x3c | no reader found | - | as the row above |
| `matchUpContinueAddDfXLimit` | f32 | +0x38 | +0x40 | no reader found | - | as the row above |
| `matchUpContinueAddMfXLimit` | f32 | +0x3c | +0x44 | no reader found | - | as the row above |
| `matchUpContinueAddZLimit` | f32 | +0x40 | +0x48 | no reader found | - | as the row above |
| `matchUpContinueDistSub` | f32 | +0x44 | +0x4c | no reader found | - | as the row above |
| `matchUpCountMidToLastDefault` | u32 | +0x48 | +0x50 | no reader found | - | as the row above |
| `matchUpCountOverTopDanger` | u32 | +0x4c | +0x54 | no reader found | - | as the row above |
| `matchUpCountOverTopDefault` | u32 | +0x50 | +0x58 | no reader found | - | as the row above |
| `matchUpCountTopToMidCaution` | u32 | +0x54 | +0x5c | no reader found | - | as the row above |
| `matchUpCountTopToMidSafe` | u32 | +0x58 | +0x60 | no reader found | - | as the row above |
| `matchUpDfXLimit` | f32 | +0x5c | +0x64 | no reader found | - | as the row above |
| `matchUpFwXLimit` | f32 | +0x60 | +0x68 | no reader found | - | as the row above |
| `matchUpLimitDistDefensiveAwareness0` | f32 | +0x64 | +0x6c | no reader found | - | as the row above |
| `matchUpLimitDistDefensiveAwareness1` | f32 | +0x68 | +0x70 | no reader found | - | as the row above |
| `matchUpMfXLimit` | f32 | +0x6c | +0x74 | no reader found | - | as the row above |
| `matchUpMustContinueDist` | f32 | +0x70 | +0x78 | no reader found | - | as the row above |
| `matchUpStartLine` | u32 | +0x74 | +0x7c | no reader found | - | as the row above |
| `matchUpStartLineMax` | f32 | +0x78 | +0x80 | no reader found | - | as the row above |
| `matchUpZLimit` | f32 | +0x7c | +0x84 | no reader found | - | as the row above |
| `maxSandDist` | f32 | +0x80 | +0x88 | no reader found | - | as the row above |
| `predictionFrame` | u32 | +0x88 | +0x90 | no reader found | - | as the row above |
| `upperConnectionParam` | f32 | +0x8c | +0x94 | no reader found | - | as the row above |
