# support.o (constant_team.bin)

**What it governs.** How fast a man goes to the place where he offers himself for a pass. **Not where that place is**: distance, angle and timing of the support have no reader here.

**The strongest knobs**

1. `distDash` and `distDashQuick`: from how far away he sprints there.
2. `distRun`: from how far away he runs.

**Traps**

- 50 of 58 values have no reader: `angleMax...`, `baseDist...`, `supportDist...`, `spaceRectLength`, `style[...]`, `waitTimeMax`. They look like the heart of support play and do nothing. The place is worked out in the exe
  (docs/re/pes-re-off-ball.md).
- `distDashQuick` is not a second speed: it is the value `distDash` turns into when the place lies ahead.
- The margins make him slower to change his pace, not slower.

## The calculation

`140996690`, each step for a man on his way to support:

```
d = way to the place;   x = how much of it is forwards
sprint from   distDash + (distDashQuick - distDash) * clamp(x / distXDashQuick)
run    from   distRun
jog    from   distJog;    else walk
every limit:  + its margin for a pace he does not have yet,  - its margin for one he already has
the exe:  one pace faster beyond 5.5 m, or beyond 3 m when slow, for a man told to support from close by;  sprint in his first 0.2 s
```

In words: with `distDashQuick` below `distDash` men sprint forwards sooner than sideways or back. Low values mean lively support and tired legs.

## For the patch

Worked out from the code with the installed values. What it changes over a whole match is known only where this page says *measured*.

| installed | what the code makes of it | other values |
|---|---|---|
| `distDash` 20, `distDashQuick` 11, `distRun` 6, all margins larger | Men go to their support places more slowly: they sprint only from 20 m and run from 6 m on. Less stamina used, the carrier waits longer for help. | Stock is 12, 8 and 4. |

25 more changed values, all distances and angles of the support, have no reader. That they change nothing was proven by a match with nonsense in them.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `distDash` | f32, m | +0x3c | +0x44 | live | `140996690` | From here on he sprints. Lower: more sprints off the ball. |
| `distDashMargin` | f32, m | +0x40 | +0x48 | live | `140996690` | Hysteresis of the sprint. |
| `distDashQuick` | f32, m | +0x44 | +0x4c | live | `140996690` | The same limit for a place straight ahead. |
| `distJog` | f32, m | +0x48 | +0x50 | live | `140996690` | From here on he jogs, below he walks. |
| `distJogMargin` | f32, m | +0x4c | +0x54 | live | `140996690` | Hysteresis of the jog. |
| `distRun` | f32, m | +0x60 | +0x68 | live | `140996690` | From here on he runs. |
| `distRunMargin` | f32, m | +0x64 | +0x6c | live | `140996690` | Hysteresis of the run. |
| `distXDashQuick` | f32, m | +0x68 | +0x70 | live | `140996690` | How far ahead the place must be for `distDashQuick` to hold in full. |
| `angleMax` | f32 | +0x0 | +0x8 | no reader found | - | No reader found. |
| `angleMaxAdjust` | f32 | +0x4 | +0xc | no reader found | - | as the row above |
| `angleMaxFront` | f32 | +0x8 | +0x10 | no reader found | - | as the row above |
| `angleMaxMargin` | f32 | +0xc | +0x14 | no reader found | - | as the row above |
| `angleSubAbsMax` | f32 | +0x10 | +0x18 | no reader found | - | as the row above |
| `angleSubAbsMaxMargin` | f32 | +0x14 | +0x1c | no reader found | - | as the row above |
| `baseDistMax` | f32 | +0x18 | +0x20 | no reader found | - | as the row above |
| `baseDistMaxAdjust` | f32 | +0x1c | +0x24 | no reader found | - | as the row above |
| `baseDistMaxMargin` | f32 | +0x20 | +0x28 | no reader found | - | as the row above |
| `baseXDistMax` | f32 | +0x24 | +0x2c | no reader found | - | as the row above |
| `baseXDistMaxAdjust` | f32 | +0x28 | +0x30 | no reader found | - | as the row above |
| `baseXDistMaxMargin` | f32 | +0x2c | +0x34 | no reader found | - | as the row above |
| `baseZDistMax` | f32 | +0x30 | +0x38 | no reader found | - | as the row above |
| `baseZDistMaxAdjust` | f32 | +0x34 | +0x3c | no reader found | - | as the row above |
| `baseZDistMaxMargin` | f32 | +0x38 | +0x40 | no reader found | - | as the row above |
| `distMax` | f32 | +0x50 | +0x58 | no reader found | - | as the row above |
| `distMaxAdjust` | f32 | +0x54 | +0x5c | no reader found | - | as the row above |
| `distMaxMargin` | f32 | +0x58 | +0x60 | no reader found | - | as the row above |
| `distRequestPass` | f32 | +0x5c | +0x64 | no reader found | - | as the row above |
| `lowerConnectionParam` | f32 | +0x6c | +0x74 | no reader found | - | as the row above |
| `spaceRectLength` | f32 | +0x70 | +0x78 | no reader found | - | as the row above |
| `style[0..19]` | u32 | +0xa0+0x4i | +0x7c+0x4i | no reader found | - | as the row above |
| `supportDist` | f32 | +0x78 | +0xcc | no reader found | - | as the row above |
| `supportDistAdjust` | f32 | +0x7c | +0xd0 | no reader found | - | as the row above |
| `supportDistAdjustBase_Long` | f32 | +0x80 | +0xd4 | no reader found | - | as the row above |
| `supportDistSituation` | f32 | +0x84 | +0xd8 | no reader found | - | as the row above |
| `supportDistSituationBack` | f32 | +0x88 | +0xdc | no reader found | - | as the row above |
| `supportDistSituationSide` | f32 | +0x8c | +0xe0 | no reader found | - | as the row above |
| `thicknessPillar` | f32 | +0x90 | +0xe4 | no reader found | - | as the row above |
| `upperConnectionParam` | f32 | +0x94 | +0xe8 | no reader found | - | as the row above |
| `waitTimeMax` | f32 | +0x98 | +0xec | no reader found | - | as the row above |

## Worth measuring

`distDash` 20 and `distDashQuick` 11 against 6 and 4 (sprints per man, stamina at the end).
