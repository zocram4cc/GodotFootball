# grounderpass.o (constant_player.bin)

**What it governs.** The ground pass: how fast the ball arrives, how flat it leaves the foot, when a short pass is chipped over a
man's foot, and how far a human player's power gauge counts against the help of the assist.

**The strongest knobs**

1. `receiveSpeed[]`: the speed with which the ball arrives. It sets the tempo of all ground passing.
2. `paraMinSpeedRate` and `paraMaxSpeedRate`: how much slower a poor passer plays than a good one.
3. `manualBlendManualRateGage*[]`: how much the human's own gauge counts at assist levels 1 and 2.
4. `lob.*`: how often a good passer lifts a short pass over a near opponent.
5. `angleY.*`: how flat the pass is.

**Traps**

- Only `receiveSpeed[0..2]` occur, and `[3]` in one special mode. The index is the ground, 0 fast, 1 normal, 2 slow, from the length of the grass and
  the wetness of the pitch (the table is in [ball](ball.md)). Tune `[1]` first; `[4]` and `[5]` are never asked for.
- `search.angleRate` and `search.searchMaxDist` have no reader we could find. Whom a ground pass goes to is decided with angles and
  distances written in the exe; of the file only `distRate` and `searchMinDist` take part.
- `lob.*` works only for a passer with Low Pass 80 or more. That number is in the exe.
- `lob.lobHeightDist*` runs over the length of the pass, but between `lob.enemyDistMin` and `lob.enemyDistMax`, which are distances
  to the opponent. Moving those two moves the height as well.
- `manual.*` is in metres of pass length, not in speed.

## How fast it arrives

Seen in code, `1406DBB30`, asked by the launch `140819200`. `q` is the quality of the kick, 0 to 1: Low Pass with the pass
skills and the weaker foot counted in (`14071D770`).

```
arrive = (receiveSpeed[pitch] - brake + (0.7 + 0.3 * q) * push) * (paraMin + (paraMax - paraMin) * q)          km/h
```

In words: a base speed for the pitch, less when a hard ball would hurt, more when somebody could cut it out, and all of it a
little slower for poor passers.

`push` and `brake` are in the exe. `push` is about 10 + 5 * q for a lane an opponent can reach, and up to 3 + 5 * q for passes
forward or in from the side. `brake` is up to 6 km/h for a short pass (6 to 10 m) through a safe lane or to a man with an
opponent close by, and up to 8 km/h for a pass backwards. Both are for the computer and for assisted passes. A pass by gauge gets
neither; at assist level 1 it loses up to 3.5 km/h under 12 m.

```
rest of push  = clamp((AddDistMax - over)  / (AddDistMax - AddDistMin))      over  = gauge distance shorter than the mate's
rest of brake = clamp((DecDistMax - under) / (DecDistMax - DecDistMin))      under = gauge distance longer than the mate's
```

In words: at assist level 2, the further your gauge is from the distance to the man, the less the game corrects the speed for you.

## How far it is aimed

Seen in code, `14080ECE0`, `140833CD0` and `140819200`.

```
by gauge = GageMin + (GageMax - GageMin) * clamp((gauge - 0.2) / 0.8)                                    m
w        = Weak[level] or Strong[level] + ParaMaxAdd * q         Strong when the gauge asks for more than the distance to the man
           1 with no man found or at level 0;   0 at level 3;   0 at level 2 when both distances differ by less than threshold
length   = w * by gauge + (1 - w) * distance to the man
```

In words: the pass length is a mix of what you pressed and where your man stands, and `w` is your share. The computer always plays
as level 3, to the man.

## How flat it leaves

Seen in code, `14071CDE0`, launch height in degrees.

```
angle = Min + (Max + 1 - 5 * q^2 - Min) * clamp((distance - distMin) / (distMax - distMin))
```

In words: long passes start a little higher, and a good passer keeps them up to 5 degrees flatter.

The exe then pulls this toward 12 to 13 degrees over 5 to 10 m for a first-time pass of a fast ball, toward 7 to 13 degrees for some
kicking motions when an opponent stands in the lane, and at last clamps it to the range of the motion (`14071E050`).

The speed of the launch is limited by the same table as shots (`14071ECF0`, see [shoot](shoot.md)): 90 km/h, for weak passing motions
less.

## For the patch

Worked out from the code with the installed values. What it changes over a whole match is known only where this page says *measured*.

| installed | what the code makes of it | other values |
|---|---|---|
| `paraMinSpeedRate` 0.82, `paraMaxSpeedRate` 0.92 | All ground passes arrive 8 to 9 percent slower than in stock, weak passers' and good ones' alike. | To set poor passers apart from good ones, lower only the first. |
| `search.searchMinDist` 1 | A pass may go to a man one metre away. |  |
| `lob.*` | A few more chips over a near leg. |  |
| `angleY.*` | Hardly to be felt. |  |

## Fields

### Speed at the receiver

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `receiveSpeed[0..5]` | f32, km/h | +0xc0+0x4i | +0x94+0x4i | live | `1406DBB30`, `140819200` | Arrival speed by ground: `[1]` normal, `[0]` fast, `[2]` slow. Higher: quicker passing, harder first touches, fewer interceptions. Lower: slow play, passes get cut out. |
| `paraMinSpeedRate` | f32, factor | +0x2c | +0x8c | live | `1406DBB30` | Share of that speed for a passer of quality 0. Lower: poor passers play soft balls. |
| `paraMaxSpeedRate` | f32, factor | +0x28 | +0x88 | live | `1406DBB30` | Share for quality 1. Above 1 good passers fizz it. |
| `calcRecieveSpeed.autoRecieveSpeedAddDistMin` | f32, m | +0x54 | +0x1c | live | `1406DBB30` | Assist level 2: gauge longer than the way to the man by this much still gets the full extra speed. |
| `calcRecieveSpeed.autoRecieveSpeedAddDistMax` | f32, m | +0x50 | +0x18 | live | `1406DBB30` | From here on none. Must stay above Min. |
| `calcRecieveSpeed.autoRecieveSpeedDecDistMin` | f32, m | +0x5c | +0x24 | live | `1406DBB30` | The same for the brake, when the gauge is shorter than the way to the man. |
| `calcRecieveSpeed.autoRecieveSpeedDecDistMax` | f32, m | +0x58 | +0x20 | live | `1406DBB30` | From here on the brake is off. |

### Height

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `angleY.distMin` | f32, m | +0x4c | +0x14 | live | `14071CDE0`, `140819200`, `14081B950` | Up to this distance the pass leaves at angleForDistMin. |
| `angleY.distMax` | f32, m | +0x48 | +0x10 | live | `14071CDE0`, `140819200`, `14081B950` | From this distance at angleForDistMax. |
| `angleY.angleForDistMin` | f32, deg | +0x44 | +0xc | live | `14071CDE0`, `140819200`, `14081B950` | Launch angle of a short pass. Higher: short passes hop. |
| `angleY.angleForDistMax` | f32, deg | +0x40 | +0x8 | live | `14071CDE0`, `140819200`, `14081B950` | Launch angle of a long one, plus 1, minus up to 5 for good passers. Higher: long ground passes fly over a stretched leg, and bounce at the receiver. |

### Chip over a near opponent (Low Pass 80 or more; the ground pass and, with its own length, the through pass)

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `lob.passDistMax` | f32, m | +0x84 | +0x50 | live | `1406DDF00` | Longest ground pass that may be chipped; the exe adds 1 m. A second test wants less than 14 m on another distance. |
| `lob.passDistMaxThrough` | f32, m | +0x88 | +0x54 | live | `1406DDF00` | Longest through pass that may be chipped. |
| `lob.enemyDistMin` | f32, m | +0x74 | +0x40 | live | `1406DDF00`, `140819200` | The opponent must be at least this far from the passer. Also the lower end for the height. |
| `lob.enemyDistMax` | f32, m | +0x70 | +0x3c | live | `1406DDF00`, `140819200` | And nearer than this minus 1 m, in front, in the first half of the pass and within 35 degrees. Higher: more chips. Also the upper end for the height. |
| `lob.enemyXPos` | f32, m | +0x78 | +0x44 | live | `1406DDF00` | How far beside the line he may stand. Higher: more chips. |
| `lob.lobHeightDistMin` | f32, m | +0x80 | +0x4c | live | `140819200` | Peak of the chip for a pass as short as enemyDistMin. |
| `lob.lobHeightDistMax` | f32, m | +0x7c | +0x48 | live | `140819200` | Peak for a pass as long as enemyDistMax or longer. |

### The human's gauge

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `manual.distForGageMin` | f32, m | +0x94 | +0x5c | live | `14080ECE0` | Pass length at gauge 0.2 and below. |
| `manual.distForGageMax` | f32, m | +0x90 | +0x58 | live | `14080ECE0` | Pass length at full gauge. |
| `gageManualTest` | bool | +0xc | +0x38 | live | `140819200`, `140833CD0` | Off: the gauge plays no part, all ground passes go to the man's distance. |
| `manualBlendManualRateGageStrong[0..3]` | f32, 0..1 | +0xa0+0x4i | +0x60+0x4i | live | `140819200`, `140833CD0` | Your share when the gauge asks for more than the distance to the man, by assist level. Only `[1]` and `[2]` matter: level 0 is 1 and level 3 is 0 in the exe. |
| `manualBlendManualRateGageWeak[0..3]` | f32, 0..1 | +0xb0+0x4i | +0x70+0x4i | live | `140819200`, `140833CD0` | Your share when it asks for less. Low values forgive a short press. |
| `manualBlendParaMaxAdd` | f32, 0..1 | +0x20 | +0x80 | live | `140819200`, `140833CD0` | Added to the share for a passer of quality 1. Below 0: good passers get more help. |
| `manualBlendthreshold` | f32, m | +0x24 | +0x84 | live | `140819200`, `140833CD0` | Level 2: within this difference the pass goes exactly to the man. 0: your share always counts. |
| `passAssistLevel` | u32, -1, 0..3 | +0x30 | +0x90 | live | `140819200`, `140833CD0` | -1: as set in the menu. Any other value forces that level on all human players for ground passes. |

### Whom it goes to

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `search.distRate` | f32, factor | +0xe8 | +0xb4 | live | `1405C5140` | Weight of the distance in the choice of the man (`1405C5140`); the angle counts besides it. Higher: the man at the distance of your gauge wins over the one you point at. |
| `search.searchMinDist` | f32, m | +0xf0 | +0xbc | live | `1405C6A30` | Nearest man who can be chosen (`1405C6A30`). |
| `search.angleRate` | f32 | +0xe0 | +0xac | no reader found | - | No reader found. |
| `search.searchMaxDist` | f32 | +0xec | +0xb8 | no reader found | - | No reader found. |
| `search.debugDisp_searchBasePoint` | bool | +0xe4 | +0xb0 | no reader found | - | No reader found. |
| `debug.angleXZ` | f32 | +0x60 | +0x28 | no reader found | - | No reader found. |
| `debug.dist` | f32 | +0x64 | +0x2c | no reader found | - | as the row above |
| `debug.enable` | bool | +0x68 | +0x30 | no reader found | - | as the row above |
| `debug.recieveBallSpeed` | f32 | +0x6c | +0x34 | no reader found | - | as the row above |

## Worth measuring

`receiveSpeed[2]` 28 against 40 (time a pass takes, interceptions per match). `paraMinSpeedRate` 0.82 against 0.5. `lob.enemyXPos`
1.45 against 4 (chips per match).
