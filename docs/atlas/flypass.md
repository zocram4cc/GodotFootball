# flypass.o (constant_player.bin)

**What it governs.** The lofted pass: how high it goes, how far the human's gauge sends it, whom it looks for, and how far beside the
receiver it is aimed.

**The strongest knobs**

1. `height.heightForDistMax*`: the arc of the long ball. Higher is slower and easier to run under.
2. `height.heightForDistMin*`: the arc of the short lob.
3. `search.searchMaxDist`: how far away a man can be to be chosen by the human's pass.
4. `manual.distForGage*` with `manual.interpolateRate`: the length for a given gauge.
5. `search.passTargetDist*Offset`: how far to the side of the man the cross-field ball is laid.

**Traps**

- `heightForDist*Skill` is the peak for a man with the Low Lofted Pass skill, but only for balls of more than 32 m, more than 10 degrees
  away from straight ahead, in open play and with no opponent in the way. Those limits are in the exe.
- Set pieces do not use the height fields: there the peak is 1 m at 10 m rising to 8 m at 50 m, in the exe.
- `heightForDist*ParaMin` is for the poor passer and `ParaMax` for the good one, so ParaMax is normally the **lower** number.
- `*AdjustAngleXZMax` are not angles but factors on an offset in metres, and they work for human players only.
- The offset is zero for a pass straight up or down the pitch. `xAxisAngle*` does this; `zAxisAngle*` has no reader we could find.
- Speed is not in this object. It follows from length and peak and is cut at 98 % of the limit of the kicking motion (`14071ECF0`, see
  [shoot](shoot.md)). A very low peak at long range therefore falls short.

## How high

Seen in code, `140814640`; `q` is the quality of the kick, 0 to 1, from Lofted Pass with skills and the weaker foot.

```
near = MinParaMin + (MinParaMax - MinParaMin) * q
far  = MaxParaMin + (MaxParaMax - MaxParaMin) * q
peak = near + (far - near) * clamp((distance - distMin) / (distMax - distMin))                          m
```

In words: the longer the pass, the higher it goes; a good passer plays it flatter. The game then looks for the launch that has
this peak and comes down on the target.

The high lofted pass (the second kind on the pad) uses the four `_high` fields and does not ask for quality.

## How far

Seen in code, `14080EBA0`, `140833CD0`, `140814640`.

```
by gauge = GageMin + (GageMax - GageMin) * clamp((gauge - 0.2) / 0.8)^(interpolateRate + 1)              m
length   = w * by gauge + (1 - w) * distance to the man
```

In words: as with the ground pass, your gauge and the man's distance are mixed, and `w` is your share. See
[grounderpass](grounderpass.md); the only difference is a third table for a gauge above 0.95. The computer plays to the man.

## Whom it looks for

Seen in code, `142107D00`. The pass the human asks for is a point: direction of the stick, length by gauge.

```
points = (angle to the man - smallest such angle) * angleRate + (his distance to the point - smallest such distance) * distRate
```

In words: the man nearest to the direction and the point wins; one degree weighs `angleRate`, one metre `distRate`.

Only men between `searchMinDist` and `searchMaxDist` from the ball and within a cone from a table in the exe count, and at first only
those within 0.9 * searchMaxDist of the point. At assist level 3 there is no minimum distance.

## Where beside him

Seen in code, `140976C10`.

```
offset = (MinOffset + (MaxOffset - MinOffset) * clamp((distance - DistMin) / (DistMax - DistMin)))
         * clamp((angle to the goal-to-goal line - ZeroAngle) / (MaxAngle - ZeroAngle)) * side[level]     m
```

In words: a ball across the pitch is laid some metres in front of the man, or behind him if you point to his own goal's side; a ball
straight up the pitch goes to his feet.

## For the patch

Worked out from the code with the installed values. What it changes over a whole match is known only where this page says *measured*.

| installed | what the code makes of it | other values |
|---|---|---|
| `search.searchMaxDist` 34 | A lofted pass finds nobody beyond 34 m: a human's long switches fly by the gauge alone, to a place instead of a man. | 50 to 60 for long balls to a man. |
| `search.passTargetDistMin/Max` 9 / 27, `...Offset` 8 / 5 | Turned round against stock: short balls are now laid farther (8 m) into the way of the man than long ones (5 m). | For stock's order the smaller offset at the short distance. |
| `height.distMin` 6, `heightForDistMinPara...` 1.2, `heightForDistMax...` 4.67 / 5.86 | Flatter lofted balls at all distances; the full arc is reached 3 m sooner. |  |
| `defenceSideAdjustAngleXZMax[]` smaller, `attackSide...[2]` 0.8 | At the higher assist levels balls into the way of the attack are favoured more. |  |

## Fields

### Height

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `height.distMin` | f32, m | +0x58 | +0x34 | live | `140814640`, `14081B950` | Up to here the "DistMin" peak. |
| `height.distMax` | f32, m | +0x50 | +0x2c | live | `140814640`, `14081B950` | From here the "DistMax" peak. Lower: middle-range balls already get the full arc. |
| `height.heightForDistMinParaMin` | f32, m | +0x74 | +0x50 | live | `140814640`, `14081B950` | Peak of a short lob by a poor passer. |
| `height.heightForDistMinParaMax` | f32, m | +0x70 | +0x4c | live | `140814640`, `14081B950` | The same by a good passer. |
| `height.heightForDistMaxParaMin` | f32, m | +0x64 | +0x40 | live | `140814640`, `14081B950` | Peak of a long ball by a poor passer. Higher: it hangs, defenders get there. |
| `height.heightForDistMaxParaMax` | f32, m | +0x60 | +0x3c | live | `140814640`, `14081B950` | The same by a good passer. Lower: driven long balls, until the speed limit of the motion lets them drop short. |
| `height.heightForDistMinSkill` | f32, m | +0x78 | +0x54 | live | `140814640` | Replaces the near peak for the Low Lofted Pass. As that needs more than 32 m, it matters only while distMax is above that. |
| `height.heightForDistMaxSkill` | f32, m | +0x68 | +0x44 | live | `140814640` | Replaces the far peak: this is the Low Lofted Pass. |
| `height.distMin_high` | f32, m | +0x5c | +0x38 | live | `140814640` | As distMin, for the high lofted pass. |
| `height.distMax_high` | f32, m | +0x54 | +0x30 | live | `140814640` | As distMax, for the high lofted pass. |
| `height.heightForDistMin_high` | f32, m | +0x7c | +0x58 | live | `140814640` | Its peak at short range. |
| `height.heightForDistMax_high` | f32, m | +0x6c | +0x48 | live | `140814640` | Its peak at long range. |

### The human's gauge

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `manual.distForGageMin` | f32, m | +0x84 | +0x60 | live | `14080EBA0` | Length at gauge 0.2 and below. A free lofted through ball without a target uses 0.8 of these lengths. |
| `manual.distForGageMax` | f32, m | +0x80 | +0x5c | live | `14080EBA0` | Length at full gauge. |
| `manual.interpolateRate` | f32, exponent - 1 | +0x88 | +0x64 | live | `14080EBA0` | 0 = straight. Higher: half gauge goes shorter, the length comes late. |
| `gageManualTest` | bool | +0x8 | +0x28 | live | `140833CD0` | Off: the kick request no longer mixes the gauge in. The launch `140814640` still does. |
| `manualBlendManualRateGageStrong[0..3]` | f32, 0..1 | +0xa0+0x4i | +0x78+0x4i | live | `140814640`, `140833CD0` | Your share when the gauge asks for more than the distance to the man, by assist level; only levels 1 and 2 matter. |
| `manualBlendManualRateGageWeak[0..3]` | f32, 0..1 | +0xb0+0x4i | +0x88+0x4i | live | `140814640`, `140833CD0` | Your share when it asks for less. |
| `manualBlendManualRateGageMax[0..3]` | f32, 0..1 | +0x90+0x4i | +0x68+0x4i | live | `140814640`, `140833CD0` | Your share with a gauge of 0.95 and more, in place of the other two, at levels 1 and 2. |
| `manualBlendParaMaxAdd` | f32, 0..1 | +0x20 | +0x98 | live | `140814640`, `140833CD0` | Added to the share for a passer of quality 1. |
| `manualBlendthreshold` | f32, m | +0x24 | +0x9c | live | `140814640`, `140833CD0` | Level 2: within this difference the ball goes exactly to the man. |
| `passAssistLevel` | u32, -1, 0..3 | +0x28 | +0xa0 | live | `140814640`, `140833CD0` | -1: as set in the menu; any other value forces that level on human players for lofted passes. |

### Whom it looks for (human players)

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `search.searchMinDist` | f32, m | +0xe0 | +0xc4 | live | `142107D00` | Nearest man who can be chosen; none at assist level 3. When the own keeper kicks from the hand it rises toward 35 with the gauge. |
| `search.searchMaxDist` | f32, m | +0xdc | +0xc0 | live | `142107D00` | Farthest man who can be chosen. Set too low, long switches find nobody and fly by gauge alone. |
| `search.angleRate` | f32, points per deg | +0xc0 | +0xa4 | live | `142107D00` | Weight of the direction of the stick. |
| `search.distRate` | f32, points per m | +0xc8 | +0xac | live | `142107D00` | Weight of the gauge. |
| `search.debugDisp_searchBasePoint` | bool | +0xc4 | +0xa8 | no reader found | - | No reader found. |

### Where beside him

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `search.passTargetDistMin` | f32, m | +0xd4 | +0xb8 | live | `140976C10` | Up to here the offset is passTargetDistMinOffset. |
| `search.passTargetDistMax` | f32, m | +0xcc | +0xb0 | live | `140976C10` | From here it is passTargetDistMaxOffset. |
| `search.passTargetDistMinOffset` | f32, m | +0xd8 | +0xbc | live | `140976C10` | Offset of a short ball. Higher: he has to run for it. |
| `search.passTargetDistMaxOffset` | f32, m | +0xd0 | +0xb4 | live | `140976C10` | Offset of a long ball. |
| `search.xAxisAngleZeroAngle` | f32, deg | +0xe8 | +0xcc | live | `140976C10` | Up to this angle away from the goal-to-goal line there is no offset. |
| `search.xAxisAngleMaxAngle` | f32, deg | +0xe4 | +0xc8 | live | `140976C10` | From this angle the full offset. |
| `search.zAxisAngleZeroAngle` | f32 | +0xf0 | +0xd4 | no reader found | - | No reader found. |
| `search.zAxisAngleMaxAngle` | f32 | +0xec | +0xd0 | no reader found | - | No reader found. |
| `attackSideAdjustAngleXZMax[0..3]` | f32, factor | +0x30+0x4i | +0x8+0x4i | live | `140976C10` | Share of the offset by assist level, when the stick points to the attacking side of the man. |
| `defenceSideAdjustAngleXZMax[0..3]` | f32, factor | +0x40+0x4i | +0x18+0x4i | live | `140976C10` | The same when it points to the side of his own goal. |

## Worth measuring

`height.heightForDistMaxParaMin` and `ParaMax` 5.9 and 4.7 against 9 and 9 (peak and time of long balls). The offsets, the search and
the gauge fields cannot be seen in a match of two computers.
