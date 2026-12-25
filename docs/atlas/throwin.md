# throwin.o (constant_match.bin)

**What it governs.** The throw-in: how far a human's throw goes and whom it finds, how fast it flies, when a man takes it quickly.

**The strongest knobs**

1. `search.distFarNormal`, `search.distFarLongPara`: the longest throw, without and with the skill **Long Throw**.
2. `speed.baseMinKph`, `speed.baseMaxKph`: how fast the ball flies.
3. `seamlessThrowin.dist`: from how far away a man may take the ball and throw without a pause.

**Traps**

- The speed for throwers without the skill is at 80 percent of the way from the smallest to the largest, with it at 100 percent. The 80 is in the exe.
- `longThrowSupport.adjustRate` works only with `mode` 1; at stock it is 0, and then `enable` means a second, longer search for a receiver.
- The computer's choice of a receiver is in [ballplayerSetplay](ballplayerSetplay.md).

## The calculation

```
length = distNear .. distMiddle   for the bar from 0 to gageMiddle,   distMiddle .. distFar   for the rest          1409BB360
speed  = (baseMinKph + p * (baseMaxKph - baseMinKph)) + adjustSpeed * clamp((way - adjustDistMin) / (adjustDistMax - adjustDistMin))
         p = 0.8, with Long Throw 1                                                                                 14081C640
receiver: mode 1: the man nearest to the point aimed at, counting angles above 15 degrees as distance, and twice the marked ones (not proven);
          mode 0: only within 5 m of it and 30 degrees                                                              1409BB950
quick throw: ball within seamlessThrowin.dist of him and not more than touchLineDist farther out                    1407945C0
```

In words: the first six tenths of the bar are for short throws, the rest for long ones.

## For the patch

Nothing is changed here.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `longThrowSupport.adjustRate` | f32, share | +0x20 | +0x8 | read, no effect at stock | `1409BBF10` | Only with mode 1: how far the throw is pulled to the receiver found. |
| `longThrowSupport.enable` | bool, switch | +0x24 | +0xc | live | `1409BBE10`, `1409BBF10` | A second search over the whole length when the first finds nobody. |
| `longThrowSupport.mode` | u32, 0 or 1 | +0x28 | +0x10 | live | `1409BBE10`, `1409BBF10` | See above. |
| `mode` | u32, 0 or 1 | +0x4 | +0x14 | live | `1409BB950` | How the receiver is found, see above. |
| `move.beginAngle` | f32, degrees | +0x30 | +0x18 | live | `140793590` | The thrower steps along the line when his aim is farther than this to the side. |
| `move.possibleDist` | f32, m | +0x34 | +0x1c | live | `140793590` | How far he may step. |
| `seamlessThrowin.dist` | f32, m | +0x40 | +0x20 | live | `1407945C0` | See above. Higher: more quick throws. |
| `seamlessThrowin.touchLineDist` | f32, m | +0x44 | +0x24 | live | `1407945C0` | See above. |
| `search.distFarLongPara` | f32, m | +0x50 | +0x28 | live | `1409BB360`, `1409BB950` | Longest throw with Long Throw. |
| `search.distFarNormal` | f32, m | +0x54 | +0x2c | live | `1409BB360`, `1409BB950` | Longest throw without it. |
| `search.distMiddle` | f32, m | +0x58 | +0x30 | live | `1409BB360` | Length at `gageMiddle`. |
| `search.distNear` | f32, m | +0x5c | +0x34 | live | `1409BB360` | Shortest throw. |
| `search.gageMiddle` | f32, share | +0x60 | +0x38 | live | `1409BB360` | Place on the bar. |
| `speed.adjustDistMax` | f32, m | +0x70 | +0x3c | live | `14081C640` | Way for the whole of `adjustSpeed`. |
| `speed.adjustDistMin` | f32, m | +0x74 | +0x40 | live | `14081C640` | From here on it counts. |
| `speed.adjustSpeed` | f32, km/h | +0x78 | +0x44 | live | `14081C640` | Added for long throws. |
| `speed.baseMaxKph` | f32, km/h | +0x7c | +0x48 | live | `14081C640` | See above. |
| `speed.baseMinKph` | f32, km/h | +0x80 | +0x4c | live | `14081C640` | See above. |
