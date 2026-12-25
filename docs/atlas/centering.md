# centering.o (constant_player.bin)

**What it governs.** Little. The cross is made almost wholly by numbers in the exe; this object adds a few corrections to them and
some switches.

**The strongest knobs**

1. `adjustSpeed`: the speed with which an ordinary cross arrives.
2. `adjustAngle`: how steeply it leaves.
3. `isValid_lowLob` and `isSkillLowLob`: whether the low cross exists, and for whom.
4. `adjustSpeedHigh`, `adjustAngleHigh`: the same two for the high cross. Both are 0 at stock, so nobody notices them.
5. `allowAngleWidth[]`: how strictly the human's stick is obeyed.

**Traps**

- 24 of 40 values have no reader we could find: among them all limits of the crossing zone (`limit*`), the curve of the cross
  (`centeringCurve*`), the maximum speeds (`centeringMaxSpeed*`), the gauge (`adjustGage*`) and `adjustSpeedGrounder`.
- The fields that work are **corrections**, not values. `adjustSpeed` 10 does not mean 10 km/h.
- `allowAngleWidth[3]` is for full assist and for the computer, and holds 180: no limit.

## The cross in numbers of the exe

Seen in code, `14080FA80` (launch), `14069AE40` (angle), `14069B350` (speed while planning). `d` is the distance from ball to target.

```
angle   = 12.3 + 3 * clamp((55 - d) / 40) + adjustAngle                          deg
          23   + 3 * clamp((55 - d) / 40) + adjustAngleHigh                      high cross
arrival = 65 + 8 * clamp((d - 15) / 25) + adjustSpeed                            km/h
          50 + 8 * clamp((d - 15) / 25) + adjustSpeedHigh                        high cross; never below 36
```

In words: the game first picks how steep and how hard the cross should come, both hardly dependent on the distance, and then
searches for a launch that does it. The two fields per kind are added to those picks.

- The angle is where the search starts; it may move from 5 degrees below to 8 degrees above (`14086B690`).
- The launch is capped at 90 km/h plus what the motion allows for good crossers, never above the limit of `14071ECF0`.
- The ball meets the target at his height plus 10 cm, at most 2.56 m.
- The ground cross uses none of this object: 70 to 92 km/h while planning, 85 as cap.
- Whom the computer crosses to and when is in docs/re/pes-re-carrier-ai.md 4.4 (the Cross plan, 40 to 80 percent).

## For the patch

Worked out from the code with the installed values. What it changes over a whole match is known only where this page says *measured*.

| installed | what the code makes of it | other values |
|---|---|---|
| `allowAngleWidth[]` 12.5 / 24.5 / 47.5 | At every assist level the cross of a human goes to a man somewhat more readily, against the stick. | 0 at the lowest level for a cross that only follows the stick. |
| `adjustAngle` 2.1, `adjustSpeed` 9.84 | Not to be told from stock. | A change that is felt: `adjustSpeed` by 5 and more, `adjustAngle` by 3 and more. |

18 more changed values have no reader.

## Fields

### Speed and height

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `adjustSpeed` | f32, km/h | +0x14 | +0x28 | live | `14080FA80` | Added to the wished arrival speed of the ordinary cross. Higher: whipped, hard to clear, hard to head on target. Lower: floating. |
| `adjustSpeedHigh` | f32, km/h | +0x1c | +0x30 | live | `14069B350`, `14080FA80` | The same for the high cross, and added to its speed when the computer judges whether the ball gets there in time (`14069B350`). |
| `adjustAngle` | f32, deg | +0x0 | +0x8 | live | `14069AE40` | Added to the launch angle of the ordinary cross. Higher: over the first defender, slower. Lower: cut out at the near post. |
| `adjustAngleHigh` | f32, deg | +0x4 | +0xc | live | `14069AE40` | The same for the high cross. |
| `adjustSpeedGrounder` | f32 | +0x18 | +0x2c | no reader found | - | No reader found; the ground cross has its speed in the exe. |
| `centeringMaxSpeedHigh` | f32 | +0x30 | +0x5c | no reader found | - | No reader found. |
| `centeringMaxSpeedLow` | f32 | +0x34 | +0x60 | no reader found | - | as the row above |
| `centeringCurveAdjustMax` | f32 | +0x28 | +0x54 | no reader found | - | No reader found. |
| `centeringCurveBase` | f32 | +0x2c | +0x58 | no reader found | - | as the row above |

### The low cross

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `isValid_lowLob` | bool | +0x3d | +0x69 | live | `1409803D0` | Off: the low whipped cross never happens. |
| `isSkillLowLob` | bool | +0x3c | +0x68 | live | `1409803D0` | On: only with the skill Low Lofted Pass. Off: everybody may, if place and angle fit (18 to 50 m, from outside the box, within 75 degrees of facing). |
| `forceLowLob` | bool | +0x3a | +0x66 | read, switched off | `1409803D0` | On: the skill, distance and angle tests are skipped and every normal cross from the zone is tried as a low one. |

### Aiming (human players)

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `allowAngleWidth[0..3]` | f32, deg | +0x80+0x4i | +0x44+0x4i | live | `14097FE90` | By assist level. A new target that lies further from the stick than this is refused if it is also further off than the present one. Lower: the cross follows the stick. `[3]` is for full assist. |
| `stickTest` | bool | +0x56 | +0x8e | live | `14097E310` | Off: the stick has no part in choosing the point; `allowAngleWidth` is not asked. |
| `gageTest` | bool | +0x3b | +0x67 | live | `14097E310` | Off: neither stick nor gauge set the wished point of the cross. |
| `searchTest` | bool | +0x54 | +0x8c | live | `140981970`, `142107310` | On: the man is searched around the point from stick and gauge, everywhere on the pitch. Off: around a point 12.5 to 50 m away, only near the opponent's box. |
| `searchTest2016` | bool | +0x55 | +0x8d | live | `142107310` | On: men are weighed by where they will be a third of a second later. Off: by distance and angle now. |
| `adjustSearchAngleRate[0..3]` | f32 | +0x60+0x4i | +0x18+0x4i | no reader found | - | No reader found. |
| `adjustStartPointRate[0..3]` | f32 | +0x70+0x4i | +0x34+0x4i | no reader found | - | No reader found. |
| `adjustGageFarZ` | f32 | +0x8 | +0x10 | no reader found | - | No reader found. |
| `adjustGageNearZ` | f32 | +0xc | +0x14 | no reader found | - | as the row above |
| `limitBackX` | f32 | +0x40 | +0x6c | no reader found | - | No reader found. |
| `limitFrontX` | f32 | +0x44 | +0x70 | no reader found | - | as the row above |
| `limitZRate[0..3]` | f32 | +0x90+0x4i | +0x74+0x4i | no reader found | - | as the row above |
| `searchMaxDist` | f32 | +0x4c | +0x84 | no reader found | - | No reader found. The search has 12.5 and 50 m in the exe. |
| `searchMinDist` | f32 | +0x50 | +0x88 | no reader found | - | as the row above |
| `debugDisp` | bool | +0x38 | +0x64 | read, no effect at stock | `14097E310`, `140981970` | Two functions read it to draw help lines; nothing of the play hangs on it (not proven from what follows the reads). |
| `debugDisp_searchBasePoint` | bool | +0x39 | +0x65 | no reader found | - | No reader found. |

## Worth measuring

`adjustSpeed` 10 against 30, `adjustAngle` 2 against 15 (arrival speed and peak of crosses). `isSkillLowLob` 0.
