# goalKick.o (constant_player.bin)

**What it governs.** Where the keeper's long ball goes: how far it is aimed for a given gauge, and which team-mate it is meant for. Not
only the goal kick: the punt out of the hands uses the same two distances.

**The strongest knobs**

1. `distManualBase` and `distManualDelta`: the length of every keeper's ball that has no receiver, and the longest one to a receiver.
2. `distMaxBase` and `distMaxDelta`: how far away a receiver may stand to be chosen.
3. `angleBase`: how exactly he must stand in the direction.

**Traps**

- "Manual" does not mean manual passing. A ball to a chosen man is cut to `distManualBase + distManualDelta` too when he stands farther off.
- A punt without a receiver never goes beyond **50 m**, whatever you enter: hard-coded in `1409CE630`.
- With no gauge at all the length is taken at gauge **0.6** (0.02 in one special mode of the match, which we have not named).
- A length here is not where the ball lands. `140810840` turns it back into a gauge, and that gauge into a speed, both with numbers of the
  exe (below). Lengths under 15 m or over 60 m change nothing any more.
- When a goal kick is struck with a gauge and `goalKickMode` in [setplayGuideCommon](setplayGuideCommon.md) is on, as it is at stock, the kick
  goes by that gauge directly and the length from this object is **passed over**.

## The calculation

### Length and direction, `1409784D0`

Asked by the goal kick's aim (`1440D8900`, skipped for a man whom a human steers) and by the keeper's punt (`1409CE630`).

```
no receiver:   point = ball + direction * (distManualBase + distManualDelta * gauge)      gauge 0 counts as 0.6
               direction at most 80 degrees off the way to the opponent's goal
receiver:      point = the receiver; if he is farther than distManualBase + distManualDelta, a point that far on the line to him
```

In words: the gauge stretches the ball from the shortest to the longest length; a man beyond the longest gets a ball that falls short.

### From length to speed, `140810840` and `140816DB0`

```
gauge = the player's, if goalKickMode is on and he used one;   else 0.05 + 0.95 * clamp((length - 15) / 45)
```

In words: without a gauge of its own the ball is struck as if the gauge had been filled as far as the length asks. The speed that follows is
the one of a free kick: see [freekick](freekick.md). A punt has a function of its own, `140816590`, that solves the flight to the point with
fixed angles and speeds.

### Whom it is for, `140978930`

Asked by the goal kick's aim only when a receiver is wanted and none is named.

```
nearest  = distMinBase + distMinDelta * gauge            m from the keeper
farthest = distMaxBase + distMaxDelta * gauge
angle    = angleBase + angleDelta * (1 - gauge)          degrees to either side of the direction
points   = 3 * (1 - his angle / angle) + 2 * (1 in the middle between nearest and farthest, 0 at both ends)
```

In words: of the men inside a ring and a sector, the one closest to the direction wins, and a man in the middle of the ring beats one
at its edge. A soft kick looks in a wider sector and nearer, a hard one in a narrower one and farther out. Nobody inside: a ball
without a receiver.

## For the patch

Worked out from the code with the installed values. What it changes over a whole match is known only where this page says *measured*.

| installed | what the code makes of it | other values |
|---|---|---|
| `distMinBase` 1, `distMaxBase` 22, `distMaxDelta` 26 | Goal kicks and punts find near men too; the farthest receiver is at 48 m instead of 65. |  |
| `distManualBase` 16, `...Delta` 29 | A human's full gauge gives 45 m instead of 60. |  |
| `angleDelta` 8 | A short press gives a much higher ball than a long one. |  |

## Fields

@fields
angleBase | live | degrees | The sector's half width at full gauge. Higher: men farther off the direction are found.
angleDelta | live | degrees | What a gauge of 0 adds to it.
distManualBase | live | m | Length at gauge 0. Higher: longer punts, up to 50 m, and longer goal kicks where no gauge is used.
distManualDelta | live | m | What a full gauge adds. The sum with the base is also the longest ball to a receiver.
distMaxBase | live | m | Farthest receiver at gauge 0.
distMaxDelta | live | m | What a full gauge adds to it.
distMinBase | live | m | Nearest receiver at gauge 0. Higher than `distMaxBase` at some gauge: nobody is ever found there.
distMinDelta | live | m | What a full gauge adds to it.
@end

## Worth measuring

`distManualBase` 16 against 40 (where goal kicks and punts come down).
