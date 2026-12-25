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

@fields
distDash | live | m | From here on he sprints. Lower: more sprints off the ball.
distDashMargin | live | m | Hysteresis of the sprint.
distDashQuick | live | m | The same limit for a place straight ahead.
distJog | live | m | From here on he jogs, below he walks.
distJogMargin | live | m | Hysteresis of the jog.
distRun | live | m | From here on he runs.
distRunMargin | live | m | Hysteresis of the run.
distXDashQuick | live | m | How far ahead the place must be for `distDashQuick` to hold in full.
* | dead | | No reader found.
@end

## Worth measuring

`distDash` 20 and `distDashQuick` 11 against 6 and 4 (sprints per man, stamina at the end).
