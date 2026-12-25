# freekick.o (constant_player.bin)

**What it governs.** By name whether long passes from free kicks are also used in play, and their speed. We found no code that asks for
this object, neither by its number nor through a pointer kept elsewhere.

**The strongest knobs:** none.

**Trap.** The free kick is one of the places where the exe holds everything: `140816DB0` has the numbers below built in. Only spin and a
few corrections come from tables, the `setplayGuide*` objects.

## What decides a dead ball instead

`140816DB0` launches the lofted free kick, the corner and the goal kick when a gauge is used, and the free kick at goal. (A free kick
without a gauge goes the way of an ordinary pass: [flypass](flypass.md).)

```
D = distance of the ball from the penalty area's line or from the middle of the pitch across, whichever is more      m
gauge up to 0.4:   speed = 45 + 35 * gauge / 0.4 + 10 * clamp((D - 10) / 25) + 4 * stick
gauge above 0.4:   w = 2 * (gauge - 0.5)
                   speed = 87 + w * (101.5 + 7 * KP^2 - 7 * clamp((35 - D) / 35) - 87) + 8 * stick * (1 - w)          km/h
                   KP = clamp((KickingPower - 40) / 55);  103 in place of 101.5 in one kind of restart
```

In words: the first 40 percent of the gauge do most of the work, from 45 to 80 km/h; the rest leads to about 100. Kicking Power is worth
7 km/h at most, and only at full gauge. `stick` is the up and down of the stick, -1 to 1.

The free kick at goal, `14080E9D0`:

```
limit = 100 + 20 * KP^2
speed = the smaller of: limit   and   93 + 20 * clamp((distance to goal - 20) / 20) + 7 * stick          km/h
```

In words: from 20 m about 93 km/h, from 40 m up to 113, but nobody beyond his limit: 100 for a weak kicker, 120 for the best. **The gauge
does not count for the speed of the shot**, only for its rise. One single player, number 1624, is written into the exe with 110 in
place of 93 and a limit of 140.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `longpassInplayUse` | bool | +0x0 | +0x8 | no reader found | - | No reader found. |
| `longpassSpeedKPHMax` | f32 | +0x4 | +0xc | no reader found | - | as the row above |
| `longpassSpeedKPHMin` | f32 | +0x8 | +0x10 | no reader found | - | as the row above |
