# ball.o (constant_match.bin)

**What it governs.** The ball on its own: air drag, swerve, knuckling, bounce and rolling. Everything here holds for every ball, whoever kicked it. The computer's players use the same numbers when they work out where the ball will be.

**The strongest knobs**

1. `frictionRollRateMax`, `...Min`, `...Stop`: how fast a rolling ball slows down, per ground.
2. `magnusRate`: how much spin bends the flight. All curl, dip and float of the game go through this one number.
3. `boundRate`: how high it bounces.
4. `airRegistNormal`: air drag as a whole.
5. `dragSpeedMin`, `dragSpeedMax`: between which speeds the drag falls off.

**Traps**

- The numbers `[0]` to `[5]` are **grounds**, not parts of the match: 0 fast, 1 normal, 2 slow, 3 a special mode. A change to one of them is felt only on that ground. The function that chooses the ground (`1408723D0`) gives 0 to 3 only.
- Gravity, the weight and size of the ball, and the most speed that counts for swerve are in the exe.
- `frictionRollRate...` are factors **per step**, 54 a second: 0.972 means it keeps a fifth of its speed after one second, 0.969 a sixth. The third decimal matters.
- `natualBoundA/B` is not the bounce but its **least size**: the reason why a fast rolling ball never lies quite still on the grass.
- All `topSpin...`, `backSpin...`, `overRot...`, `natunalRollBackSpinRate` and `nonSpinTop...` have no reader. `pitchCondition` has none either; the pitch comes from the match settings.
- `debugKick...`, `curve`, `roll` work only with `speedCustom` or `rotationCustom` on. They then replace the speed or spin of **every** kick.

## Which ground

The game looks up two match settings, each 0 to 2, in a table in the exe (`14349F718`):

| | 0 | 1 | 2 |
|---|---|---|---|
| 0 | 2 | 1 | 1 |
| 1 | 2 | 1 | 0 |
| 2 | 1 | 0 | 0 |

By their names in the exe they are the length of the grass (long, normal, short) and the pitch (dry, normal, wet) (not proven); normal and normal gives 1. A live match had 1 too. 3 is taken in one special mode.

## The calculation

### In the air, `140874470`

```
drag      = airRegistNormal * 0.5 * 1.293 * 0.0371 * v * v'
v'        = v                              below dragSpeedMin (57 km/h)
            2 * dragSpeedMin - v           between: the drag gets smaller as the ball gets faster
            v - 2 * (dragSpeedMax - dragSpeedMin)      above dragSpeedMax (97 km/h)
swerve    = magnusRate * 0.0127 * spin x way of the ball,   v counted up to 85 km/h (exe)
knuckler  = no spin of its own: a new small spin every 0.4 s, taken from six random ones;   v counted up to nonSpinMax, none below nonSpinMin;   times nonSpinRate
gravity   = 9.80665 (exe)
```

In words: a hard shot flies nearly without drag at about 97 km/h and is braked harder again above. Pulling `dragSpeedMin` down makes middling shots and long balls carry farther.

### Bounce, `140876360`

```
up     = max(speed down, least) * boundRate * (1 + boundCheckBoundAddRate/100 * k) + topspin or backspin part
least  = natualBoundA * speed along + natualBoundB           in km/h
k      from 0 at boundBoundSpeedMin to 1 at boundBoundSpeedMax (speed down)
spin part = rollToBoundAdd * r^2,   r from 0 to 1 as the ball turns between rollToBoundRollMin and ...Max times a second
```

In words: 0.7 means it comes up with 70 percent of the speed, so to half the height.

### Along the ground

```
speed along = speed * friction                                each step in which it touches
friction    = frictionRollRateMax  at frictionRollSpeedMax km/h and above
              frictionRollRateMin  at frictionRollSpeedMin
              frictionRollRateStop at frictionRollSpeedStop and below;   in between a straight line
              * (1 - boundCheckFrictionAddRate/100 * how hard it falls, from boundFrictionSpeedMin to Max)
it stops below stopSpeed (km/h)
```

In words: at stock a ball slows most when it is fast and when it is nearly still, least at 8 km/h.

### Spin and ground

```
the spin turns towards plain rolling by      boundToRotationBaseXZ + boundToRotationAddRateXZ * how hard it falls (SpeedMinXZ .. MaxXZ)   each touch
the spin about the upright axis by           ...Y in the same way
in return the ball gets up to rollToSpeedMaxKPH of speed from its spin, full at rollToSpeedMaxRoll turns a second,
      times rollToSpeedSpeedYRateBase for a flat bounce, up to 1 for a steep one (rollToSpeedSpeedYMax, ...Min)
no more turns than boundRollMax a second after a touch
```

In words: topspin makes it jump forwards at the bounce, backspin holds it back; `rollToSpeedMaxKPH` is how much. A higher `...BaseXZ` makes a backspun ball roll normally after fewer touches.

### The little hop of hard ground passes

A flat ball faster than `grounderSpeed`, falling at less than 1 in `grounderCTan`, gets with a chance of 1 in `gounnderprob` a push down of `grounderBoundYAdd` of its speed, and so hops, and loses a little (`grounderFrictionRate`).

## For the patch

| field | now | instead |
|---|---|---|
| `boundToRotationBaseXZ`, `...SpeedMin/MaxXZ` | The ball falls into plain rolling after fewer touches when it bounces softly, and later when it bounces hard. | |
| `rollToSpeedMaxKPH` 20 (stock 18) | Spin counts for a tenth more at the bounce. | |
| `nonSpinMax` 106 | One km/h more than stock: not to be seen. | For wilder knucklers `nonSpinRate`. |
| `frictionRollSpeedMax[5]` 0 | Ground 5, which is never chosen. Nothing. | |

## Fields

@fields
airRegistNormal | live | factor | Higher: more drag, shorter long balls, slower shots at the goal.
backSpin* | dead | | No reader found.
boundBoundSpeedMax | live | km/h | See "Bounce".
boundBoundSpeedMin | live | km/h | See there.
boundCheckBoundAddRate* | live | percent | Livelier bounce for a hard fall.
boundCheckFrictionAddRate* | live | percent | More speed lost along the ground for a hard fall.
boundCheckRotationDecRate | live | percent | Less gain from the spin for a hard fall. 0 at stock.
boundFrictionSpeedMax | live | km/h | Fall for the full `boundCheckFrictionAddRate`.
boundFrictionSpeedMin | live | km/h | From here on it counts.
boundRate* | live | share | Height of the bounce. The keeper's judgement of a bouncing ball uses it too (`140865F20`).
boundRollMax | live | turns/s | Most spin after a touch.
boundRotationSpeedMax | live | km/h | Range of `boundCheckRotationDecRate`.
boundRotationSpeedMin | live | km/h | The same.
boundToRotationAddRateXZ* | live | share | See "Spin and ground".
boundToRotationAddRateY* | live | share | The same for side spin.
boundToRotationBaseXZ* | live | share | See there. Higher: rolls plainly sooner.
boundToRotationBaseY* | live | share | The same for side spin.
boundToRotationSpeedMaxXZ* | live | km/h | Fall for the full share.
boundToRotationSpeedMaxY* | live | km/h | The same for side spin.
boundToRotationSpeedMinXZ* | live | km/h | From here on it counts.
boundToRotationSpeedMinY* | live | km/h | The same for side spin.
curve | live | turns/s | Only with `rotationCustom`.
debugKickAngle | live | degrees | Only with `speedCustom`.
debugKickSpeed | live | km/h | Only with `speedCustom`.
dragSpeedMax | live | km/h | See "In the air". Lower: hard shots are braked more.
dragSpeedMin | live | km/h | See there. Lower: middling balls fly farther.
frictionRollRateMax* | live | factor per step | Fast rolling balls. Higher: hard ground passes keep their speed.
frictionRollRateMin* | live | factor per step | Middling speed. Higher: passes run longer.
frictionRollRateStop* | live | factor per step | The last metres. Lower: it dies sooner.
frictionRollSpeedMax* | live | km/h | See "Along the ground".
frictionRollSpeedMin* | live | km/h | See there.
frictionRollSpeedStop* | live | km/h | See there.
gounnderprob* | live | one in | Chance of the hop. Higher: rarer. **0 would end the game**: the exe divides by it.
grounderBoundYAdd | live | share | Size of the hop.
grounderCTan | live | ratio | How flat the ball must come in.
grounderFrictionRate | live | factor | Speed kept in the hop.
grounderSpeed | live | km/h | Least speed for it.
magnusRate | live | factor | Higher: more curl, dip and float for all kicks.
natualBoundA* | live | share | Least bounce, by the speed along.
natualBoundB | live | km/h | Least bounce, fixed part.
natunalRollBackSpinRate* | dead | | No reader found.
naturalRoll | live | turns/s | Topspin given to a kick that asks for none, by its kind (`14086C100`).
nonSpinMax | live | km/h | Knuckler: speed up to which the flutter grows.
nonSpinMin | live | km/h | Below this none.
nonSpinRate | live | factor | Size of the flutter.
nonSpinTop* | dead | | No reader found.
overRot* | dead | | No reader found.
pitchCondition | dead | | No reader found.
rollToBoundAdd | live | share | Added to the bounce by spin.
rollToBoundRollMax | live | turns/s | Spin for the whole of it.
rollToBoundRollMin | live | turns/s | From here on.
rollToSpeedMaxKPH* | live | km/h | Speed gained or lost by spin at a touch.
rollToSpeedMaxRoll | live | turns/s | Spin for the whole of it.
rollToSpeedSpeedYMax | live | ratio | Steepness for the whole of it.
rollToSpeedSpeedYMin | live | ratio | From here on.
rollToSpeedSpeedYRateBase* | live | share | What a flat touch gets.
roll | live | turns/s | Only with `rotationCustom`.
rotationCustom | live | switch | See Traps. Off at stock.
speedCustom | live | switch | See Traps. Off at stock.
stopSpeed | live | km/h | Below this it lies still.
topSpin* | dead | | No reader found.
@end

## Worth measuring

`frictionRollRateMin[1]` 0.982 against 0.986 (passes that arrived). `magnusRate` 0.035 against 0.045 (shots on target).
