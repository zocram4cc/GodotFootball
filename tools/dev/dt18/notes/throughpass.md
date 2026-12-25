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

@fields
### Speed at the meeting point
basePassGetSpeed | live | km/h | Highest arrival speed of a ground through ball at no gauge. Higher: through balls are hit harder and run on to the keeper. Lower: soft balls, defenders catch up.
adjustPassGetSpeed | live | km/h | Added at full gauge, and always for the computer.
basePassGetSpeedFly | live | km/h | The same for the lofted through ball.
adjustPassGetSpeedFly | live | km/h | Added at full gauge, and always for the computer.
passGetSpeedTest | live | | Off: there is no limit on the arrival speed; the four fields above do nothing.
### Height
angleYMax | live | deg | Launch angle from distMaxAngleY on. Higher: long through balls hop over a stretched leg and are harder to run on to. The range of the kicking motion clamps it.
distMinAngleY | live | m | Up to here the ball leaves flat.
distMaxAngleY | live | m | From here at angleYMax.
useSinCurveAngleY | live | | On: the angle rises fast at first. Off: evenly.
injectionAngleMax | live | deg | Steepest lofted through ball. Lower: it is cut out more, or not steep enough to drop behind the line. The exe starts at 20, so lower values than that act as 20.
### Meeting point
adjustRatePassGetFrame | live | factor | Stretches every man's time to the ball. Higher: the pass is played later and further into space. As it holds for both sides, it does not simply favour the runner.
searchLengthMin | live | m | Shortest way from the runner to the ball. Higher: never to his feet. 77 for a test made another match at once.
searchLengthMax_fly | live | m | Longest, lofted ball.
searchLengthMax | live | m | Longest, ground ball. Lower: nearer to his feet, less behind the line.
passFrameMargin | live | s | How much sooner than a defender the runner must be there (which side it favours is not proven). Lower: riskier balls. It counts whole steps of 1/54 s.
minFlyDistFromTarget | live | m | Lofted ball: least way past the crossing of the runner's way and the ball's.
allowAngleWidth[] | live | degrees | By assist level: how far from the stick a direction may be and still win. Higher: more help, less obedience.
stickTest3 | live | switch | Human only: see above.
stickTest1 | live | | On: the direction of the runner's point is pulled to the human's stick. Off: the solver's own direction. The computer never uses it.
### Whom it looks for
searchMinDist | live | m | Nearest man for a ground through ball (`1405C8070`); also the length that a zero gauge points to in the check below.
searchMaxDist | live | m | The length a full gauge points to when a human's target is checked against a second man (`140975710`).
searchMinDistFly | live | m | As searchMinDist, for the lofted one.
searchMaxDistFly | live | m | As searchMaxDist, for the lofted one.
searchAngleWidth[] | live | deg | By assist level. If the solved ball goes further from the stick than this, and the man himself stands 40 degrees or more off or the ball 92 or more, the man is dropped and the ball goes where you point. Not asked at full assist, so `[3]` never counts.
searchTest | live | | Which of two older rules weighs direction. Has a say mostly while searchTest2 is off.
searchTest2 | live | | On: the current way of weighing the men, by where they run. Off: the older way. Also changes the length of the gauge for other passes (`14067A570`).
debugDisp | gated | | Read once, for help lines (not proven).
### Without a reader
adjustDashSpeedRate | dead | | No reader found.
adjustFlyPassFrame | dead | | No reader found.
adjustFrame* | dead | | No reader found.
adjustMoveSpeedMax | dead | | No reader found.
adjustPassSpeedMax | dead | | No reader found.
angleAddValue | dead | | No reader found.
angleRate* | dead | | No reader found.
angleWidthMin | dead | | No reader found.
ballRouteAdjustMoveFrame | dead | | No reader found.
baseAdjustFrame | dead | | No reader found.
baseDist* | dead | | No reader found.
baseFrame | dead | | No reader found.
basePassSpeedMax | dead | | No reader found.
boundDist* | dead | | No reader found.
dashMoveSecForPassgetMin | dead | | No reader found.
debugDisp_searchBasePoint | dead | | No reader found.
distToPassgetSpeed | dead | | No reader found.
fly* | dead | | No reader found.
gage* | dead | | No reader found.
manual* | dead | | No reader found.
marginFrame_* | dead | | No reader found.
*PassTargetDist | dead | | No reader found.
moveContinueFrame* | dead | | No reader found.
passPointDistMin | dead | | No reader found.
passget* | dead | | No reader found. The meeting point of runner and ball is worked out with numbers in the exe.
targetDist* | dead | | No reader found.
wallTarget* | dead | | No reader found.
@end

## Worth measuring

`basePassGetSpeed` 32 against 70 (speed at the runner; balls that reach the keeper). `adjustRatePassGetFrame` 1 against 1.5.
