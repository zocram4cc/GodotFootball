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

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `airRegistNormal` | f32, factor | +0x0 | +0x8 | live | `140874470` | Higher: more drag, shorter long balls, slower shots at the goal. |
| `backSpinBuoyancyRate` | f32 | +0x4 | +0xc | no reader found | - | No reader found. |
| `backSpinLogRate` | f32 | +0x8 | +0x10 | no reader found | - | as the row above |
| `boundBoundSpeedMax` | f32, km/h | +0xc | +0x14 | live | `140876360` | See "Bounce". |
| `boundBoundSpeedMin` | f32, km/h | +0x10 | +0x18 | live | `140876360` | See there. |
| `boundCheckBoundAddRate[0..5]` | f32, percent | +0x110+0x4i | +0x1c+0x4i | live | `140876360` | Livelier bounce for a hard fall. |
| `boundCheckFrictionAddRate[0..5]` | f32, percent | +0x130+0x4i | +0x34+0x4i | live | `140876360` | More speed lost along the ground for a hard fall. |
| `boundCheckRotationDecRate` | u32, percent | +0x1c | +0x4c | live | `140876360` | Less gain from the spin for a hard fall. 0 at stock. |
| `boundFrictionSpeedMax` | f32, km/h | +0x20 | +0x50 | live | `140876360` | Fall for the full `boundCheckFrictionAddRate`. |
| `boundFrictionSpeedMin` | f32, km/h | +0x24 | +0x54 | live | `140876360` | From here on it counts. |
| `boundRate[0..5]` | f32, share | +0x150+0x4i | +0x58+0x4i | live | `140865F20`, `140876360` | Height of the bounce. The keeper's judgement of a bouncing ball uses it too (`140865F20`). |
| `boundRollMax` | f32, turns/s | +0x2c | +0x70 | live | `140876360` | Most spin after a touch. |
| `boundRotationSpeedMax` | f32, km/h | +0x30 | +0x74 | live | `140876360` | Range of `boundCheckRotationDecRate`. |
| `boundRotationSpeedMin` | f32, km/h | +0x34 | +0x78 | live | `140876360` | The same. |
| `boundToRotationAddRateXZ[0..5]` | f32, share | +0x170+0x4i | +0x7c+0x4i | live | `140876360` | See "Spin and ground". |
| `boundToRotationAddRateY[0..5]` | f32, share | +0x190+0x4i | +0x94+0x4i | live | `140876360` | The same for side spin. |
| `boundToRotationBaseXZ[0..5]` | f32, share | +0x1b0+0x4i | +0xac+0x4i | live | `140876360` | See there. Higher: rolls plainly sooner. |
| `boundToRotationBaseY[0..5]` | f32, share | +0x1d0+0x4i | +0xc4+0x4i | live | `140876360` | The same for side spin. |
| `boundToRotationSpeedMaxXZ[0..5]` | f32, km/h | +0x1f0+0x4i | +0xdc+0x4i | live | `140876360` | Fall for the full share. |
| `boundToRotationSpeedMaxY[0..5]` | f32, km/h | +0x210+0x4i | +0xf4+0x4i | live | `140876360` | The same for side spin. |
| `boundToRotationSpeedMinXZ[0..5]` | f32, km/h | +0x230+0x4i | +0x10c+0x4i | live | `140876360` | From here on it counts. |
| `boundToRotationSpeedMinY[0..5]` | f32, km/h | +0x250+0x4i | +0x124+0x4i | live | `140876360` | The same for side spin. |
| `curve` | f32, turns/s | +0x58 | +0x13c | live | `140874860` | Only with `rotationCustom`. |
| `debugKickAngle` | f32, degrees | +0x5c | +0x140 | live | `140874860` | Only with `speedCustom`. |
| `debugKickSpeed` | f32, km/h | +0x60 | +0x144 | live | `140874860` | Only with `speedCustom`. |
| `dragSpeedMax` | f32, km/h | +0x64 | +0x148 | live | `140874470` | See "In the air". Lower: hard shots are braked more. |
| `dragSpeedMin` | f32, km/h | +0x68 | +0x14c | live | `140874470` | See there. Lower: middling balls fly farther. |
| `frictionRollRateMax[0..5]` | f32, factor per step | +0x270+0x4i | +0x150+0x4i | live | `140876360` | Fast rolling balls. Higher: hard ground passes keep their speed. |
| `frictionRollRateMin[0..5]` | f32, factor per step | +0x290+0x4i | +0x168+0x4i | live | `140876360` | Middling speed. Higher: passes run longer. |
| `frictionRollRateStop[0..5]` | f32, factor per step | +0x2b0+0x4i | +0x180+0x4i | live | `140876360` | The last metres. Lower: it dies sooner. |
| `frictionRollSpeedMax[0..5]` | f32, km/h | +0x2d0+0x4i | +0x198+0x4i | live | `140876360` | See "Along the ground". |
| `frictionRollSpeedMin[0..5]` | f32, km/h | +0x2f0+0x4i | +0x1b0+0x4i | live | `140876360` | See there. |
| `frictionRollSpeedStop[0..5]` | f32, km/h | +0x310+0x4i | +0x1c8+0x4i | live | `140876360` | See there. |
| `gounnderprob[0..5]` | u32, one in | +0x330+0x4i | +0x1e0+0x4i | live | `140876360` | Chance of the hop. Higher: rarer. **0 would end the game**: the exe divides by it. |
| `grounderBoundYAdd` | f32, share | +0x88 | +0x1f8 | live | `140876360` | Size of the hop. |
| `grounderCTan` | f32, ratio | +0x8c | +0x1fc | live | `140876360` | How flat the ball must come in. |
| `grounderFrictionRate` | f32, factor | +0x90 | +0x200 | live | `140876360` | Speed kept in the hop. |
| `grounderSpeed` | f32, km/h | +0x94 | +0x204 | live | `140876360` | Least speed for it. |
| `magnusRate` | f32, factor | +0x98 | +0x208 | live | `140874470` | Higher: more curl, dip and float for all kicks. |
| `natualBoundA[0..5]` | f32, share | +0x350+0x4i | +0x20c+0x4i | live | `140876360` | Least bounce, by the speed along. |
| `natualBoundB` | f32, km/h | +0xa0 | +0x224 | live | `140876360` | Least bounce, fixed part. |
| `natunalRollBackSpinRate[0..5]` | f32 | +0x370+0x4i | +0x228+0x4i | no reader found | - | No reader found. |
| `naturalRoll` | f32, turns/s | +0xa8 | +0x240 | live | `14086C100` | Topspin given to a kick that asks for none, by its kind (`14086C100`). |
| `nonSpinMax` | f32, km/h | +0xac | +0x244 | live | `140874470` | Knuckler: speed up to which the flutter grows. |
| `nonSpinMin` | f32, km/h | +0xb0 | +0x248 | live | `140874470` | Below this none. |
| `nonSpinRate` | f32, factor | +0xb4 | +0x24c | live | `140874470` | Size of the flutter. |
| `nonSpinTopDownDecRate` | f32 | +0xb8 | +0x250 | no reader found | - | No reader found. |
| `nonSpinTopRiseDecRate` | f32 | +0xbc | +0x254 | no reader found | - | as the row above |
| `overRotMax[0..5]` | f32 | +0x390+0x4i | +0x258+0x4i | no reader found | - | No reader found. |
| `overRotMin[0..5]` | f32 | +0x3b0+0x4i | +0x270+0x4i | no reader found | - | as the row above |
| `pitchCondition` | u32 | +0xc8 | +0x288 | no reader found | - | No reader found. |
| `rollToBoundAdd` | f32, share | +0xd0 | +0x290 | live | `140876360` | Added to the bounce by spin. |
| `rollToBoundRollMax` | f32, turns/s | +0xd4 | +0x294 | live | `140876360` | Spin for the whole of it. |
| `rollToBoundRollMin` | f32, turns/s | +0xd8 | +0x298 | live | `140876360` | From here on. |
| `rollToSpeedMaxKPH[0..5]` | f32, km/h | +0x3d0+0x4i | +0x29c+0x4i | live | `140876360` | Speed gained or lost by spin at a touch. |
| `rollToSpeedMaxRoll` | f32, turns/s | +0xe0 | +0x2b4 | live | `140876360` | Spin for the whole of it. |
| `rollToSpeedSpeedYMax` | f32, ratio | +0xe4 | +0x2b8 | live | `140876360` | Steepness for the whole of it. |
| `rollToSpeedSpeedYMin` | f32, ratio | +0xe8 | +0x2bc | live | `140876360` | From here on. |
| `rollToSpeedSpeedYRateBase[0..5]` | f32, share | +0x3f0+0x4i | +0x2c0+0x4i | live | `140876360` | What a flat touch gets. |
| `roll` | f32, turns/s | +0xcc | +0x28c | live | `140874860` | Only with `rotationCustom`. |
| `rotationCustom` | bool, switch | +0xf0 | +0x2d8 | live | `140874860` | See Traps. Off at stock. |
| `speedCustom` | bool, switch | +0xf1 | +0x2d9 | live | `140874860` | See Traps. Off at stock. |
| `stopSpeed` | f32, km/h | +0xf4 | +0x2dc | live | `140876360` | Below this it lies still. |
| `topSpinChangeSpeed` | f32 | +0xf8 | +0x2e0 | no reader found | - | No reader found. |
| `topSpinDownDecRate` | f32 | +0xfc | +0x2e4 | no reader found | - | as the row above |
| `topSpinRiseDecRate` | f32 | +0x100 | +0x2e8 | no reader found | - | as the row above |

## Worth measuring

`frictionRollRateMin[1]` 0.982 against 0.986 (passes that arrived). `magnusRate` 0.035 against 0.045 (shots on target).
