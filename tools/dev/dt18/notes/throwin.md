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

@fields
longThrowSupport.adjustRate | gated | share | Only with mode 1: how far the throw is pulled to the receiver found.
longThrowSupport.enable | live | switch | A second search over the whole length when the first finds nobody.
longThrowSupport.mode | live | 0 or 1 | See above.
mode | live | 0 or 1 | How the receiver is found, see above.
move.beginAngle | live | degrees | The thrower steps along the line when his aim is farther than this to the side.
move.possibleDist | live | m | How far he may step.
seamlessThrowin.dist | live | m | See above. Higher: more quick throws.
seamlessThrowin.touchLineDist | live | m | See above.
search.distFarLongPara | live | m | Longest throw with Long Throw.
search.distFarNormal | live | m | Longest throw without it.
search.distMiddle | live | m | Length at `gageMiddle`.
search.distNear | live | m | Shortest throw.
search.gageMiddle | live | share | Place on the bar.
speed.adjustDistMax | live | m | Way for the whole of `adjustSpeed`.
speed.adjustDistMin | live | m | From here on it counts.
speed.adjustSpeed | live | km/h | Added for long throws.
speed.baseMaxKph | live | km/h | See above.
speed.baseMinKph | live | km/h | See above.
@end
