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

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `angleBase` | f32 | +0x0 | +0x8 | no reader found | - | No reader found. |
| `bpAngleSubAbsMax` | f32 | +0x4 | +0xc | no reader found | - | No reader found. |
| `deltaXEnd` | f32, m | +0x8 | +0x10 | live | `1409BA1D0` | How far behind the last line the run goes on. Higher: later stop, more offsides. |
| `deltaZMax` | f32, m | +0xc | +0x14 | live | `140695D60`, `1406962C0` | How far across he has gone when he runs straight. |
| `deltaZMin` | f32, m | +0x10 | +0x18 | live | `140695D60` | From here on he begins to straighten. |
| `distNear` | f32 | +0x14 | +0x1c | no reader found | - | No reader found. |
| `distPlayPointMax` | f32 | +0x18 | +0x20 | no reader found | - | No reader found. |
| `distXBpMax` | f32, m | +0x1c | +0x24 | live | `140613910` | How far ahead of the ball he may start. |
| `distXBpMax_dummyRunner` | f32, m | +0x20 | +0x28 | live | `140613910` | The same for a Dummy Runner. |
| `distXOffsideLineMax` | f32 | +0x24 | +0x2c | no reader found | - | No reader found. |
| `distXOffsideLineMin` | f32, m | +0x28 | +0x30 | live | `140613910` | How far on side he must be. |
| `fanAngle` | f32, degrees | +0x2c | +0x34 | live | `140612FC0`, `140613910` | Half width of the fan. Higher: more runs. |
| `fanAngleHalfMargin` | f32 | +0x30 | +0x38 | no reader found | - | No reader found. |
| `fanAngleHalfMargin_dummyRunner` | f32 | +0x34 | +0x3c | no reader found | - | as the row above |
| `fanAngle_dummyRunner` | f32, degrees | +0x38 | +0x40 | live | `140613910` | The same for a Dummy Runner. |
| `fanFar` | f32, m | +0x3c | +0x44 | live | `140612FC0`, `140613910` | Reach of the fan. |
| `fanFar_dummyRunner` | f32, m | +0x40 | +0x48 | live | `140613910` | The same for a Dummy Runner, and the start of the plain one's scale. |
| `fanNear` | f32, m | +0x44 | +0x4c | live | `140612FC0`, `140613910` | Added to the reach. |
| `fanOffset` | f32, m | +0x48 | +0x50 | live | `140612FC0`, `140613910` | How far behind the ball the tip lies. Higher: the fan is wider at the ball and narrower far away. |
| `moveKPHMin` | f32, km/h | +0x4c | +0x54 | live | `140614290` | Least speed of the carrier. Higher: only while dribbling forwards. |
| `scoreMin` | u32, score | +0x50 | +0x58 | live | `1409BA1D0` | Least score of a lane to aim at. |

## Worth measuring

`fanFar` 6 against 15 with `distXBpMax` 15 (through balls played, offsides).
