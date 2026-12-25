# avoid.o (constant_player.bin)

**What it governs.** How the computer's men keep out of each other's way on the pitch: how early a man bends his run around a team-mate, and in which moments he does so.

**The strongest knobs**

1. `dist`, `distInner`, `distShort`: from what distance he begins to go round a team-mate who has the ball or goes to it.
2. `distDefence`: the same towards team-mates while defending.
3. `transitionTime3`: for how long after the ball changed sides it is off for the men ahead.

**Traps**

- Of twelve times only three are read. `freeKick...`, `goalKick...`, `penaltyKick...`, `throwIn...` and all `...Time1` do nothing.
- `angleDelta` and `subtleAngleSub` have no reader, though they look like the main values.
- Nothing here counts for a man a human steers, for the man on the ball or for the one who goes to it: they never give way. It is off outside open play as well.

## The calculation

`1405BC1F0`, each frame for every man of the computer's, `1405BB1E0` before it and `1405BBAB0` for the turn:

```
off     for kickOffTime2 after a kick-off and cornerKickTime2 after a corner,
        for transitionTime3 after the ball changed sides, while fewer than two of his men are ahead of the ball
around  team has the ball:   the man on the ball: dist, inner ring distInner;   while the ball is free: distShort, inner ring 3 m
        team defends:        team-mates who are nearer to their work than he: distDefence (values near 0 count as 3 m)
from    that distance + 5 m on the way is checked
turn    = angleVelocity * step          45 for a sprinting man in one case, 70 while a restart is being set up: in the exe
```

In words: a man whose way leads through the ring around the carrier is led around it, at most so many degrees at a time. Large rings give the dribbler room and spread the team; they also keep short
passing partners away.

## For the patch

Worked out from the code with the installed values. What it changes over a whole match is known only where this page says *measured*.

| installed | what the code makes of it | other values |
|---|---|---|
| `dist` 7, `distInner` 5, `distShort` 6, `distDefence` 3 | Team-mates keep a metre more room around the man on the ball and around each other. |  |
| `angleVelocity` 55 | They go around in a tighter bend, and so begin later. |  |
| `kickOffTime2` 1, `cornerKickTime2` 7, `transitionTime3` 7 | They begin to give way sooner after a kick-off, a corner and a change of the ball. |  |

10 more changed values have no reader.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `angleDelta` | f32 | +0x0 | +0x8 | no reader found | - | No reader found. |
| `angleVelocity` | f32, degrees | +0x4 | +0xc | live | `1405BBAB0` | How hard he may turn while going round. Higher: tighter bends, later start. |
| `cornerKickTime1` | f32 | +0x8 | +0x10 | no reader found | - | No reader found. |
| `cornerKickTime2` | f32, s | +0xc | +0x14 | live | `1405BB1E0` | After a corner nobody gives way for this long. |
| `dist` | f32, m | +0x10 | +0x18 | live | `1405BC1F0` | Ring around a team-mate on the ball. Higher: more room for the carrier. |
| `distDefence` | f32, m | +0x14 | +0x1c | live | `1405BC1F0` | Ring around a team-mate while defending. Higher: defenders bunch less. |
| `distInner` | f32, m | +0x18 | +0x20 | live | `1405BC1F0` | Inner ring around the carrier, kept free in any case. |
| `distShort` | f32, m | +0x1c | +0x24 | live | `1405BC1F0` | Ring around a team-mate who is about to get a free ball. |
| `freeKickTime1` | f32 | +0x20 | +0x28 | no reader found | - | No reader found. |
| `freeKickTime2` | f32 | +0x24 | +0x2c | no reader found | - | as the row above |
| `goalKickTime2` | f32 | +0x28 | +0x30 | no reader found | - | No reader found. |
| `kickOffTime2` | f32, s | +0x2c | +0x34 | live | `1405BB1E0` | After a kick-off nobody gives way for this long. |
| `penaltyKickTime1` | f32 | +0x30 | +0x38 | no reader found | - | No reader found. |
| `penaltyKickTime2` | f32 | +0x34 | +0x3c | no reader found | - | as the row above |
| `subtleAngleSub` | f32 | +0x38 | +0x40 | no reader found | - | No reader found. |
| `throwInTime2` | f32 | +0x3c | +0x44 | no reader found | - | No reader found. |
| `transitionTime2` | f32 | +0x40 | +0x48 | no reader found | - | No reader found. |
| `transitionTime3` | f32, s | +0x44 | +0x4c | live | `1405BB1E0` | See above. Higher: more direct, more crowded counter-attacks. |
