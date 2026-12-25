# shoot.o (constant_player.bin)

**What it governs.** How fast and how steeply a shot leaves the foot, from the power gauge and the distance to goal.
It does not decide when a man shoots, nor how far the shot misses, nor how it curls.

**The strongest knobs**

1. `normalShootGageMid[]` and `normalShootGageMax[]`: the speed of every ordinary shot, human or computer.
2. `normal_dy.gageMax`: how high a full-gauge shot goes. It works for controlled shots too, against its name.
3. `normal_dy.interpolateRate`: how long the shot stays low before the gauge begins to lift it.
4. `controlShootGage*[]`: the same speed table for the controlled (finesse) shot.
5. `loop.speedForGage*`: the chip.

**Traps**

- `control_dy.gageMax` has no reader we could find. The controlled shot takes `normal_dy.gageMax`.
- `loop.angleY` has no reader we could find. The chip always leaves at 28 degrees, a number in the exe that happens to equal the
  stock value.
- The three speed tables are not "minimum, middle and maximum of the gauge". They are the speeds at gauge 0.25, 0.60 and
  0.95, joined by a parabola. A Mid entry above the straight line makes mid-gauge shots hard and flattens the top; one far
  above it makes the curve bend back, so that a fuller gauge shoots slower.
- Below 0.25 the gauge counts as 0.25, above 0.95 as 0.95. From far out the floor is higher still (see below).
- **The top of the speed table is mostly not reached.** A second function with its own table in the exe caps every
  kick by the motion used. For an instep shot that cap is 97.5 km/h standing and 118 km/h on the run, before Kicking Power
  takes its share off. Entries of 120 change only how fast the parabola climbs toward 0.95.

## How a shot gets its speed

Seen in code, `1406D9540` (speed), `14080EDE0` (limits), `1408183C0` (launch).

```
d      = distance ball -> centre of the goal, m (two steps ahead)
k      = distance shooter -> opposing keeper, m
d'     = (d*d + k*k) / (d + k)                       equal to d when k = d, less when the keeper stands in between
g      = max(gauge, 0.2 + 0.2 * clamp((d' - 15) / 15)), then clamped to 0.25 .. 0.95
row    = d' / 5, between two rows by straight line, row 5 from 25 m on
speed  = parabola through (0.25, Min[row]) (0.60, Mid[row]) (0.95, Max[row])            km/h
controlled shot with the skill Long Range Drive:
speed += 3 * clamp((gauge - 0.4) / 0.2) * ((KickingPower - 40) / 59)^2                  km/h
launch = clamp(speed, lowest, highest)                                                  from 14071ECF0
```

In words: distance picks a row of the table, the gauge picks the speed within the row, and the kicking motion cuts off what is too
fast for it. The further out, the less a soft gauge counts as soft.

The array index is the distance: `[0]` at the goal line, `[1]` 5 m, `[2]` 10 m, `[3]` 15 m, `[4]` 20 m, `[5]` 25 m and
everything beyond.

Who asks for this speed: the launch itself; the builder of the kick request (`140833CD0`), which picks the kicking motion for
that speed, so a faster table also brings bigger swings; the test whether a high first-time ball can be shot
(`1408272A0`, asks the controlled table at the lowest gauge and needs 50 km/h); and the pad command that asks "is this a hard
kick", more than 60 km/h (`1406B45D0`). Measured in a match: nothing yet.

## What the exe decides instead

All of this is seen in code, `14071ECF0`, called for every shot, pass and cross.

| limit | value |
|---|---|
| table per kind of kicking motion, `14344EDA0`, lowest and highest speed, standing / moving forward faster than 12 km/h | instep 30..97.5 / 30..118; other shot classes 30..97.5 / 30..105, 30..105 / 30..105, 30..90 / 30..95, 30..83 / 30..87 |
| Kicking Power (KP) on an instep shot | highest -= (25 moving, 7.5 standing) * (1 - ((KP - 40) / 56)^2). KP 70 on the run: about -18 km/h, so 100 at most. From gauge 0.75 to 1.0 up to 70 % of the loss is forgiven |
| direction of the kick against the body | up to -35 % (standing) or -40 % (moving) for shots across or behind the body, a few percent for the easy directions, with a random part that good Kicking Power makes smaller |
| weaker foot | highest = min(highest, 100 + 20 * weak foot accuracy / 3) |
| a ball that already moves | adds up to 17 % of its speed (counted to 70 km/h) when it is met the right way |
| instep shot on such a ball | highest = mean of the value so far and 118 (standing) or 122 (moving), minus a random 0 .. 10 * (1 - KP^2) |
| an opponent leaning in | up to -17 % on speeds of 75 to 120 when his Physical Contact is higher by 20 |
| headers | 70 km/h at most, 45 for two of the header kinds, plus a Heading term |

The set-piece state has its own path (`14080EDE0`): 70 km/h, rising to 100 while a distance the match keeps per side goes from
24 to 30 m (not proven: ball to goal). **`shoot.o` is not asked there.** Whether a shot goes wide is decided in `1408397A0` out of Finishing and the
situation (docs/re/pes-re-kick-accuracy.md); the computer's gauge comes from its own code (docs/re/pes-re-carrier-ai.md 5.1:
finesse 0.6 to 0.9, chip 0.55 to 0.75).

## For the patch

Worked out from the code with the installed values. What it changes over a whole match is known only where this page says *measured*.

| installed | what the code makes of it | other values |
|---|---|---|
| `advanceLoop.*` | Chips and lobs: softer and lower for a soft gauge, a little higher for a full one at long range, and the full arc from 38 m instead of 50. |  |

The speed tables of the ordinary shot are those of the stock game.

## Fields

@fields
### Speed of the ordinary shot
normalShootGageMin[] | live | km/h | Speed at gauge 0.25 and below, by distance. Higher: a tapped shot comes harder. From 15 m on the gauge floor rises to 0.4 at 30 m, so the far rows of this table are only a support of the curve, not a speed that occurs.
normalShootGageMid[] | live | km/h | Speed at gauge 0.60. The best single knob for shot speed, because most shots lie between 0.4 and 0.8 and no cap touches it.
normalShootGageMax[] | live | km/h | Speed at gauge 0.95 and above. Works up to the cap of the motion (97.5 standing, 118 moving, less Kicking Power); beyond that it only steepens the curve.
### Speed of the controlled shot
controlShootGageMin[] | live | km/h | As above, for the controlled shot. The entry for the current distance is also the speed with which PES tests whether a high ball can be hit first time: below 50 km/h that shot is not offered.
controlShootGageMid[] | live | km/h | As above.
controlShootGageMax[] | live | km/h | As above. Long Range Drive adds up to 3 km/h on top.
### Height of the shot (not used by Advanced Shooting, where the target sets the height)
normal_dy.gageMin | live | km/h upwards | `up = Min + (Max - Min) * g^(rate + 1)`, `g = clamp((gauge - 0.1) / 0.9)`; the angle is `asin(up / speed)`. In words: the gauge sets how fast the ball climbs, not its angle. This is the lift of the softest shot. Higher: even a tap leaves the ground.
normal_dy.gageMax | live | km/h upwards | Lift at full gauge, for ordinary **and** controlled shots (the controlled one adds -0.2 to +0.75 by distance 15 to 25 m). As a speed, not an angle: the same lift on a faster shot is a flatter shot. Raising it sends long shots over the bar, lowering it keeps them down. Within 15 m the exe adds up to half of the angle on top, beyond 10 m a little for the distance.
normal_dy.interpolateRate | live | exponent - 1 | How late the lift comes. 0 = straight line; the stock 0.5 = power 1.5. Higher: shots stay low until the gauge is nearly full, then rise fast. Values below 0 count as 0.
control_dy.gageMin | live | km/h upwards | Lift of the softest controlled shot.
control_dy.gageMax | dead | | No reader found. The code that reads `control_dy.gageMin` two instructions earlier loads `normal_dy.gageMax` for both kinds.
control_dy.interpolateRate | live | exponent - 1 | As `normal_dy.interpolateRate`, for the controlled shot. A man with Long Range Drive counts 5 % less gauge here.
### Chip, basic and manual shooting
loop.speedForGageMin | live | km/h | Speed of the chip at gauge 0.1. The angle is fixed at 28 degrees, so this is its length.
loop.speedForGageMax | live | km/h | Speed of the chip at full gauge.
loop.manualRate | live | 0..1 | 1 = the chip is only gauge, 28 degrees and stick. Below 1 the rest is taken from a solved lob that comes down at the target, with the peak height of `advanceLoop.*`. Lower: chips land where they should whatever the gauge says. Above 1 counts as 1 at the test, so leave it in 0..1.
loop.angleY | dead | | No reader found. The 28 degrees are in the code (`140817AF0`: sine and cosine of 28).
### Chip, Advanced Shooting; also the solved part of the chip above
advanceLoop.distMin | live | m | Distance ball to target up to which the "Min" heights below hold.
advanceLoop.distMax | live | m | Distance from which the "Max" heights hold; between the two a straight line. Must stay above distMin.
advanceLoop.heightMinForGageMin | live | m | Peak of the lob at distMin or nearer, soft gauge (0.2 and below).
advanceLoop.heightMinForGageMax | live | m | The same at full gauge.
advanceLoop.heightMaxForGageMin | live | m | Peak at distMax or farther, soft gauge.
advanceLoop.heightMaxForGageMax | live | m | The same at full gauge. The solver keeps the launch between 40 and 115 km/h (25 and 115 for the mixed chip), so very low peaks at long range cannot be had.
@end

## Worth measuring

`normalShootGageMax[5]` 120 against 105: the code says almost no difference in the speed of long shots from standing men, some
for men on the run. `normal_dy.gageMax` 28 against 22: shots from 25 m over the bar. `control_dy.gageMax` 26.5 against 5:
nothing at all, if the search is right.
