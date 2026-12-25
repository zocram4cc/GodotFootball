# diagonalRun.o (constant_team.bin)

**What it governs.** The run across the defence ahead of the man on the ball: from which area it starts and how steep it goes.

**The strongest knobs**

1. `fanFar` and `fanAngle`: how large the area ahead of the ball is from which it starts.
2. `distXBpMax`: how far ahead of the ball he may be.
3. `moveKPHMin`: how fast the carrier must be.

**Traps**

- The values with `_dummyRunner` count for a man of the playing style **Dummy Runner**, and for others when a space nearby is good. Classic No. 10, Anchor Man and Orchestrator never make this run.
- For men without the style `distXBpMax` is **8 m from the exe** in one of the two cases, whatever you enter.
- `angleBase`, `distNear`, `distPlayPointMax`, `bpAngleSubAbsMax`, `distXOffsideLineMax` and the two half margins have no reader.

## The calculation

### Start, `140614290`, `140613910`, `140612FC0`

```
the carrier faces forwards and moves at least moveKPHMin
the runner is at least distXOffsideLineMin on side,   and from 1 m to distXBpMax ahead of the ball    (from 3 m behind in one case)
the runner stands in the fan:   its tip lies fanOffset behind the ball, seen against the ball's way
                                 less than fanAngle to either side of that way
                                 not farther from the ball than fanNear + fanFar     (fanFar grows from the dummy runner's value to the plain one between 5 and 14 m)
```

In words: he starts from close ahead of the carrier, where the defenders look at both. A wide, long fan gives more of these runs.

### Way and end, `140695D60`, `1409BA1D0`

```
direction = 18 degrees off straight ahead across the carrier's way, up to 43 near the last line
            the more he has already crossed (from deltaZMin to deltaZMax m to the other side), the straighter ahead
the run ends  deltaXEnd m behind the last line,   aimed at the best of three neighbouring lanes with a score above scoreMin
```

In words: a small `deltaZMax` turns the run into a sprint straight for goal soon; a large one takes him across the whole defence.

## For the patch

Worked out from the code with the installed values. What it changes over a whole match is known only where this page says *measured*.

| installed | what the code makes of it | other values |
|---|---|---|
| `fanFar_dummyRunner` 13, `distXBpMax_dummyRunner` 11 | Dummy Runners start from a wider area, but no longer from as far ahead of the ball. |  |
| `fanAngle` 16, `fanFar` 6, `moveKPHMin` 8 | For everybody else about the same number of runs as stock: narrower but longer area. |  |
| `deltaZMin` 3, `deltaZMax` 17, `deltaXEnd` 2 | They begin to straighten sooner, do so more slowly, and run a metre farther behind the line. |  |
| `distXOffsideLineMin` 1 | Only from a metre on side: fewer offsides. |  |

## Fields

@fields
angleBase | dead | | No reader found.
bpAngleSubAbsMax | dead | | No reader found.
deltaXEnd | live | m | How far behind the last line the run goes on. Higher: later stop, more offsides.
deltaZMax | live | m | How far across he has gone when he runs straight.
deltaZMin | live | m | From here on he begins to straighten.
distNear | dead | | No reader found.
distPlayPointMax | dead | | No reader found.
distXBpMax | live | m | How far ahead of the ball he may start.
distXBpMax_dummyRunner | live | m | The same for a Dummy Runner.
distXOffsideLineMax | dead | | No reader found.
distXOffsideLineMin | live | m | How far on side he must be.
fanAngle | live | degrees | Half width of the fan. Higher: more runs.
fanAngleHalfMargin* | dead | | No reader found.
fanAngle_dummyRunner | live | degrees | The same for a Dummy Runner.
fanFar | live | m | Reach of the fan.
fanFar_dummyRunner | live | m | The same for a Dummy Runner, and the start of the plain one's scale.
fanNear | live | m | Added to the reach.
fanOffset | live | m | How far behind the ball the tip lies. Higher: the fan is wider at the ball and narrower far away.
moveKPHMin | live | km/h | Least speed of the carrier. Higher: only while dribbling forwards.
scoreMin | live | score | Least score of a lane to aim at.
@end

## Worth measuring

`fanFar` 6 against 15 with `distXBpMax` 15 (through balls played, offsides).
