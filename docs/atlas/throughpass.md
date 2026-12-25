# throughpass.o (constant_player.bin)

**What it governs.** The through ball: how fast it may still be when the runner meets it, how flat it leaves, how far the lofted one
climbs to clear a defender, and which man the human's button finds. Where the ball is played to, and how far in front of the
runner, is decided by numbers in the exe **within a window that you set**: `searchLengthMin` to `searchLengthMax`.

**The strongest knobs**

1. `searchLengthMax` and `searchLengthMax_fly`: how far into space, measured from the runner, a ball may be played at most.
2. `basePassGetSpeed` with `adjustPassGetSpeed`: how fast a ground through ball may still roll at the runner.
3. `basePassGetSpeedFly` with `adjustPassGetSpeedFly`: the same for the lofted one.
4. `adjustRatePassGetFrame`: how long the game believes a man needs to reach a point, and so how far ahead of him the ball is played.
5. `angleYMax`: how much a long ground through ball lifts.
6. `searchAngleWidth[]`: how strictly the human's stick is obeyed.

**Traps**

- This is the object with the most empty names: 70 of 97 fields (lists counted once) have no reader we could find. Among them everything called
  `passget...` (the meeting point), `targetDist*`, `moveContinueFrame*`, `gageAdjust*`, `angleRate*`, `maxPassTargetDist` and `wallTarget*`.
- `searchLengthMax` looks like the range of the search for a man. It is the reach of the **place** ahead of him.
- The first version of this page said that `searchLength*`, `allowAngleWidth[]`, `stickTest3`, `passFrameMargin` and `minFlyDistFromTarget` have no reader. That was wrong: a match with nonsense in them
  became another match after 17 seconds, and that led to a fault in the search, now mended (README).
- `basePassGetSpeed` alone does not give the speed. For the computer it is always base **plus** adjust; for a human adjust grows with
  the gauge.
- That speed is an upper limit at the meeting point, not the speed of the pass.
- `searchMaxDist*` does not limit how far away a man may be. It is the length the gauge can point to in one check of the target.

## Where to

Seen in code, `140653FC0`. For the runner the game works out the shortest and the longest way from him to the point where the ball is to meet him. Both come from the exe: his speed, his place against the last line, the room to the side.

```
shortest = max(exe's value, searchLengthMin)                     lofted ball that would drop closer than minFlyDistFromTarget to a man in the line: raised
longest  = min(exe's value, searchLengthMax   on the ground,  searchLengthMax_fly   in the air)
```

Then twelve directions are tried between the two (`140651430`). A point counts only if the runner is there first, by at least `passFrameMargin` seconds.

In words: a low `searchLengthMax` plays the ball nearer to the runner's feet, a high one lets it be sent far behind the defence. It cannot make the ball longer than the exe wants, only shorter.

```
human:   the ball goes to the direction the solver liked best;  stickTest3 on: if the runner stands well to the side of the goal's direction, a neighbouring
         direction closer to the stick wins, within allowAngleWidth[assist level] degrees of it                                       14064A690
```

## Speed

Seen in code, `14081B950` (launch) and `140868AD0` (the search for the launch).

```
limit = base + adjust * g        g = 1 for the computer, clamp((gauge - 0.1) / 0.9) for a human            km/h
```

In words: the ball may arrive this fast and no faster; if it would, it is started softer and takes longer.

The start of the search is the planned time to the meeting point. The launch is held between 20 km/h and the limit of the kicking
motion (`14071ECF0`, see [shoot](shoot.md)), and in most cases to 85 km/h on the ground and 90 in the air plus something for good
passers; 110 in the air at most. All in the exe.

## Height

```
ground:  angle = angleYMax * s        t = clamp((distance - distMinAngleY) / (distMaxAngleY - distMinAngleY)),  s = sin(90 deg * t)      deg
lofted:  start at 20 degrees; + 2 degrees until the ball passes 2.4 m over every man on the way who could get there; stop at injectionAngleMax
```

In words: a short through ball stays on the ground and a long one lifts a little. The lofted one is made steeper step by step until
no defender on its way can reach it, but not beyond the maximum.

A ground through ball by a man with Low Pass 80 or more can turn into a chip over a near opponent; that is
`lob.*` of [grounderpass](grounderpass.md). A through ball played with no man found uses the height fields of [flypass](flypass.md)
and the angles of grounderpass, not this object. For a man with Curl 70 or more and an outside or inside curl the curve of through
balls over 15 to 26 m is set in the exe (`14081D460`).

## Who gets there when

Seen in code, `140655870`, asked for each man and each point the solver tries, attackers and defenders.

```
time = ((way - reach) / speed + time until free) * adjustRatePassGetFrame        never less than way / (1.1 * top speed)
```

In words: the time a man needs is his distance through his speed, plus the moment he needs to finish what he is doing; the field
stretches or shortens it all.

## For the patch

| field | now | instead |
|---|---|---|
| `searchLengthMax` 24, `..._fly` 28 | A through ball is played at most 24 (28) m ahead of the runner; stock 32 (36). Fewer balls that run on to the keeper, fewer for fast men into wide space. | |
| `allowAngleWidth[]` 12 / 24 / 120 | A little less help for human players than stock. | |
| `passFrameMargin` 0.0117 | One step of advantage is enough instead of two. | Values are rounded to steps: 0.01 to 0.027 is one, below that none. |

## Fields

### Speed at the meeting point

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `basePassGetSpeed` | f32, km/h | +0x5c | +0x7c | live | `14081B950` | Highest arrival speed of a ground through ball at no gauge. Higher: through balls are hit harder and run on to the keeper. Lower: soft balls, defenders catch up. |
| `adjustPassGetSpeed` | f32, km/h | +0x18 | +0x2c | live | `14081B950` | Added at full gauge, and always for the computer. |
| `basePassGetSpeedFly` | f32, km/h | +0x60 | +0x80 | live | `14081B950` | The same for the lofted through ball. |
| `adjustPassGetSpeedFly` | f32, km/h | +0x1c | +0x30 | live | `14081B950` | Added at full gauge, and always for the computer. |
| `passGetSpeedTest` | bool | +0xe4 | +0x134 | live | `140868AD0` | Off: there is no limit on the arrival speed; the four fields above do nothing. |

### Height

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `angleYMax` | f32, deg | +0x44 | +0x64 | live | `14081B950` | Launch angle from distMaxAngleY on. Higher: long through balls hop over a stretched leg and are harder to run on to. The range of the kicking motion clamps it. |
| `distMinAngleY` | f32, m | +0x7c | +0x9c | live | `14081B950` | Up to here the ball leaves flat. |
| `distMaxAngleY` | f32, m | +0x78 | +0x98 | live | `14081B950` | From here at angleYMax. |
| `useSinCurveAngleY` | bool | +0x154 | +0x1b0 | live | `14081B950` | On: the angle rises fast at first. Off: evenly. |
| `injectionAngleMax` | f32, deg | +0xa8 | +0xf8 | live | `140974270` | Steepest lofted through ball. Lower: it is cut out more, or not steep enough to drop behind the line. The exe starts at 20, so lower values than that act as 20. |

### Meeting point

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `adjustRatePassGetFrame` | f32, factor | +0x24 | +0x38 | live | `140655870` | Stretches every man's time to the ball. Higher: the pass is played later and further into space. As it holds for both sides, it does not simply favour the runner. |
| `searchLengthMin` | f32, m | +0x128 | +0x184 | live | `140653FC0` | Shortest way from the runner to the ball. Higher: never to his feet. 77 for a test made another match at once. |
| `searchLengthMax_fly` | f32, m | +0x124 | +0x180 | live | `140653FC0` | Longest, lofted ball. |
| `searchLengthMax` | f32, m | +0x120 | +0x17c | live | `140653FC0` | Longest, ground ball. Lower: nearer to his feet, less behind the line. |
| `passFrameMargin` | f32, s | +0xe0 | +0x130 | live | `140651430` | How much sooner than a defender the runner must be there (which side it favours is not proven). Lower: riskier balls. It counts whole steps of 1/54 s. |
| `minFlyDistFromTarget` | f32, m | +0xcc | +0x11c | live | `140653FC0` | Lofted ball: least way past the crossing of the runner's way and the ball's. |
| `allowAngleWidth[0..3]` | f32, degrees | +0x180+0x4i | +0x3c+0x4i | live | `14064A690` | By assist level: how far from the stick a direction may be and still win. Higher: more help, less obedience. |
| `stickTest3` | bool, switch | +0x13f | +0x19b | live | `14064A690` | Human only: see above. |
| `stickTest1` | bool | +0x13e | +0x19a | live | `14064DE60`, `14064E4B0`, `140656270` | On: the direction of the runner's point is pulled to the human's stick. Off: the solver's own direction. The computer never uses it. |

### Whom it looks for

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `searchMinDist` | f32, m | +0x134 | +0x190 | live | `1405C8070`, `140975710` | Nearest man for a ground through ball (`1405C8070`); also the length that a zero gauge points to in the check below. |
| `searchMaxDist` | f32, m | +0x12c | +0x188 | live | `140975710` | The length a full gauge points to when a human's target is checked against a second man (`140975710`). |
| `searchMinDistFly` | f32, m | +0x138 | +0x194 | live | `1405C8070`, `140975710` | As searchMinDist, for the lofted one. |
| `searchMaxDistFly` | f32, m | +0x130 | +0x18c | live | `140975710` | As searchMaxDist, for the lofted one. |
| `searchAngleWidth[0..3]` | f32, deg | +0x1d0+0x4i | +0x16c+0x4i | live | `14065B9D0`, `1409751E0` | By assist level. If the solved ball goes further from the stick than this, and the man himself stands 40 degrees or more off or the ball 92 or more, the man is dropped and the ball goes where you point. Not asked at full assist, so `[3]` never counts. |
| `searchTest` | bool | +0x13c | +0x198 | live | `1405C8070` | Which of two older rules weighs direction. Has a say mostly while searchTest2 is off. |
| `searchTest2` | bool | +0x13d | +0x199 | live | `1405C8070`, `14067A570` | On: the current way of weighing the men, by where they run. Off: the older way. Also changes the length of the gauge for other passes (`14067A570`). |
| `debugDisp` | bool | +0x74 | +0x94 | read, no effect at stock | `140656270`, `1409760F0` | Read once, for help lines (not proven). |

### Without a reader

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `adjustDashSpeedRate` | f32 | +0x0 | +0x8 | no reader found | - | No reader found. |
| `adjustFlyPassFrame` | f32 | +0x4 | +0xc | no reader found | - | No reader found. |
| `adjustFrameSpaceRun` | u32 | +0x8 | +0x10 | no reader found | - | No reader found. |
| `adjustFrameTime[0..3]` | f32 | +0x170+0x4i | +0x14+0x4i | no reader found | - | as the row above |
| `adjustFrameTimeBase` | f32 | +0x10 | +0x24 | no reader found | - | as the row above |
| `adjustMoveSpeedMax` | f32 | +0x14 | +0x28 | no reader found | - | No reader found. |
| `adjustPassSpeedMax` | f32 | +0x20 | +0x34 | no reader found | - | No reader found. |
| `angleAddValue` | f32 | +0x2c | +0x4c | no reader found | - | No reader found. |
| `angleRateMax` | f32 | +0x30 | +0x50 | no reader found | - | No reader found. |
| `angleRateMaxFly` | f32 | +0x34 | +0x54 | no reader found | - | as the row above |
| `angleRateMin` | f32 | +0x38 | +0x58 | no reader found | - | as the row above |
| `angleRateMinFly` | f32 | +0x3c | +0x5c | no reader found | - | as the row above |
| `angleWidthMin` | f32 | +0x40 | +0x60 | no reader found | - | No reader found. |
| `ballRouteAdjustMoveFrame` | f32 | +0x48 | +0x68 | no reader found | - | No reader found. |
| `baseAdjustFrame` | f32 | +0x4c | +0x6c | no reader found | - | No reader found. |
| `baseDistMax` | f32 | +0x50 | +0x70 | no reader found | - | No reader found. |
| `baseDistMin` | f32 | +0x54 | +0x74 | no reader found | - | as the row above |
| `baseFrame` | f32 | +0x58 | +0x78 | no reader found | - | No reader found. |
| `basePassSpeedMax` | f32 | +0x64 | +0x84 | no reader found | - | No reader found. |
| `boundDist0` | f32 | +0x68 | +0x88 | no reader found | - | No reader found. |
| `boundDist1` | f32 | +0x6c | +0x8c | no reader found | - | as the row above |
| `dashMoveSecForPassgetMin` | f32 | +0x70 | +0x90 | no reader found | - | No reader found. |
| `debugDisp_searchBasePoint` | bool | +0x75 | +0x95 | no reader found | - | No reader found. |
| `distToPassgetSpeed` | f32 | +0x80 | +0xa0 | no reader found | - | No reader found. |
| `flyDistRate` | f32 | +0x84 | +0xa4 | no reader found | - | No reader found. |
| `flyPassSpeedAdjustRate` | f32 | +0x88 | +0xa8 | no reader found | - | as the row above |
| `gageAdjustMaxSpeedFlyMinus[0..3]` | f32 | +0x190+0x4i | +0xac+0x4i | no reader found | - | No reader found. |
| `gageAdjustMaxSpeedFlyPlus[0..3]` | f32 | +0x1a0+0x4i | +0xbc+0x4i | no reader found | - | as the row above |
| `gageAdjustMaxSpeedMinus[0..3]` | f32 | +0x1b0+0x4i | +0xcc+0x4i | no reader found | - | as the row above |
| `gageAdjustMaxSpeedPlus[0..3]` | f32 | +0x1c0+0x4i | +0xdc+0x4i | no reader found | - | as the row above |
| `gageAdjustSpeedIntercept` | f32 | +0x9c | +0xec | no reader found | - | as the row above |
| `gageAdjustSpeedInterceptBase` | f32 | +0xa0 | +0xf0 | no reader found | - | as the row above |
| `gageTest1` | bool | +0xa4 | +0xf4 | no reader found | - | as the row above |
| `gageTest3` | bool | +0xa5 | +0xf5 | no reader found | - | as the row above |
| `gageTest4` | bool | +0xa6 | +0xf6 | no reader found | - | as the row above |
| `gageTest5` | bool | +0xa7 | +0xf7 | no reader found | - | as the row above |
| `manualFlyPassAngleYAdjust` | f32 | +0xac | +0xfc | no reader found | - | No reader found. |
| `manualPassAngleYAdjust` | f32 | +0xb0 | +0x100 | no reader found | - | as the row above |
| `manualPassAngleYBase` | f32 | +0xb4 | +0x104 | no reader found | - | as the row above |
| `manualPassSpeedAdjust` | f32 | +0xb8 | +0x108 | no reader found | - | as the row above |
| `manualPassSpeedBase` | f32 | +0xbc | +0x10c | no reader found | - | as the row above |
| `marginFrame_max` | u32 | +0xc0 | +0x110 | no reader found | - | No reader found. |
| `marginFrame_min` | u32 | +0xc4 | +0x114 | no reader found | - | as the row above |
| `maxPassTargetDist` | f32 | +0xc8 | +0x118 | no reader found | - | No reader found. |
| `minPassTargetDist` | f32 | +0xd0 | +0x120 | no reader found | - | as the row above |
| `moveContinueFrameAdjustZposi` | f32 | +0xd4 | +0x124 | no reader found | - | No reader found. |
| `moveContinueFrameMax` | f32 | +0xd8 | +0x128 | no reader found | - | as the row above |
| `moveContinueFrameMin` | f32 | +0xdc | +0x12c | no reader found | - | as the row above |
| `passPointDistMin` | f32 | +0xe8 | +0x138 | no reader found | - | No reader found. |
| `passgetAngleSub` | f32 | +0xec | +0x13c | no reader found | - | No reader found. The meeting point of runner and ball is worked out with numbers in the exe. |
| `passgetLineDiff` | f32 | +0xf0 | +0x140 | no reader found | - | as the row above |
| `passgetMoveAngleDiff` | f32 | +0xf4 | +0x144 | no reader found | - | as the row above |
| `passgetMoveLateDist` | f32 | +0xf8 | +0x148 | no reader found | - | as the row above |
| `passgetMoveLateFrame` | u32 | +0xfc | +0x14c | no reader found | - | as the row above |
| `passgetMoveLateRate` | f32 | +0x100 | +0x150 | no reader found | - | as the row above |
| `passgetMovePointDistMax` | f32 | +0x104 | +0x154 | no reader found | - | as the row above |
| `passgetMovePointDistMin` | f32 | +0x108 | +0x158 | no reader found | - | as the row above |
| `passgetMovePointRate` | f32 | +0x10c | +0x15c | no reader found | - | as the row above |
| `passgetOutSideDiff` | f32 | +0x110 | +0x160 | no reader found | - | as the row above |
| `passgetSpeedRate` | f32 | +0x114 | +0x164 | no reader found | - | as the row above |
| `passgetSpeedRate2` | f32 | +0x118 | +0x168 | no reader found | - | as the row above |
| `targetDistMax` | f32 | +0x140 | +0x19c | no reader found | - | No reader found. |
| `targetDistMin` | f32 | +0x144 | +0x1a0 | no reader found | - | as the row above |
| `targetDistSec` | f32 | +0x148 | +0x1a4 | no reader found | - | as the row above |
| `targetDistZMax` | f32 | +0x14c | +0x1a8 | no reader found | - | as the row above |
| `targetDistZMin` | f32 | +0x150 | +0x1ac | no reader found | - | as the row above |
| `wallTargetAdjustAngleWidth` | f32 | +0x158 | +0x1b4 | no reader found | - | No reader found. |
| `wallTargetDistFrameMax` | f32 | +0x15c | +0x1b8 | no reader found | - | as the row above |
| `wallTargetDistFrameMin` | f32 | +0x160 | +0x1bc | no reader found | - | as the row above |
| `wallTargetReverseDistRate` | f32 | +0x164 | +0x1c0 | no reader found | - | as the row above |

## Worth measuring

`basePassGetSpeed` 32 against 70 (speed at the runner; balls that reach the keeper). `adjustRatePassGetFrame` 1 against 1.5.
