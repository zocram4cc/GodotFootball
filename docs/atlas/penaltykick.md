# penaltykick.o (constant_player.bin)

**What it governs.** The penalty: how hard it is struck, in the match and in the shoot-out, and how close to the post and the bar a human's
aim can go.

**The strongest knobs**

1. `shootSpeed.minKPH`: the speed of the softest penalty; every other term is added to it.
2. `shootSpeed.gageAddKPH`: what the gauge is worth.
3. `targetPoint.widthAdd` and `targetPoint.heightAdd`: the margin to the frame, for a human taker.

**Traps**

- The speed is a plain sum and this function has **no upper limit**. The cap by kicking motion that holds back every other shot
  ([shoot](shoot.md)) is not asked here.
- `gageMin` and `gageMax` are not speeds. They say from which gauge to which gauge the speed grows.
- The margins are counted in **ball radii** (0.1087 m), not in metres: 2 means 0.22 m, one ball's width, plus half the post.
- Finishing and Place Kicking play no part in the speed, only Kicking Power does.
- Four `targetPoint` values act only where the stick is read. A computer's taker does not aim through them.
- The chipped penalty flies at an angle fixed in the exe: 20 degrees for a target under the bar, up to 35 for one on the ground.

## The calculation

### Speed, `140815BE0`

Asked once per penalty, at the kick (`1406E47A0`, action PENALTYKICK).

```
speed = minKPH
      + gageAddKPH   * clamp((gauge - gageMin) / (gageMax - gageMin))
      + heightAddKPH * (height of the target: 0 on the ground, 1 with the ball just under the bar)
      + paraAddKPH   * clamp((KickingPower - 40) / 59) * clamp((gauge - paraAddGageMin) / (paraAddGageMax - paraAddGageMin))      km/h
```

In words: the gauge makes it hard, a high target a little harder, and a strong man adds his bonus only when the gauge is nearly full.

### The chip, `140815960` and the same lines inside `140815BE0`

```
speed = loopShootSpeed.speed        rise = 20 + 15 * (nearer the ground: more) degrees
```

In words: always the same speed; gauge and abilities do not count.

### Aim, `1408ABC30` and `1408ABF50`

Asked every frame while a human aims, the second one with the other way of steering (`KeyConfig`), where the stick moves the target
step by step.

```
farthest to the side = half the goal's width  - (widthAdd  * 0.1087 + half a post)
highest              = the goal's height      - (heightAdd * 0.1087 + half the bar)
```

In words: with the stick fully over the target stays that far inside the frame. 0 puts it so that the ball's middle grazes the post; a
negative value puts it on the post or outside.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `loopShootSpeed.speed` | f32, km/h | +0x10 | +0x8 | live | `140815960` | Speed of the chip. Higher: the angle stays, so it goes over the bar sooner. |
| `shootSpeed.gageAddKPH` | f32, km/h | +0x20 | +0xc | live | `140815BE0` | Added at full gauge. Higher: the gauge matters more. |
| `shootSpeed.gageMax` | f32, gauge | +0x24 | +0x10 | live | `140815BE0` | From here on the gauge adds nothing more. Must stay above `gageMin`. |
| `shootSpeed.gageMin` | f32, gauge | +0x28 | +0x14 | live | `140815BE0` | Up to here the gauge adds nothing. |
| `shootSpeed.heightAddKPH` | f32, km/h | +0x2c | +0x18 | live | `140815BE0` | Added for a target just under the bar. |
| `shootSpeed.minKPH` | f32, km/h | +0x30 | +0x1c | live | `140815BE0` | The floor of every penalty. Higher: keepers have less time at any gauge. |
| `shootSpeed.paraAddGageMax` | f32, gauge | +0x34 | +0x20 | live | `140815BE0` | From here on Kicking Power counts in full. Must stay above `paraAddGageMin`. |
| `shootSpeed.paraAddGageMin` | f32, gauge | +0x38 | +0x24 | live | `140815BE0` | Below it Kicking Power counts nothing. |
| `shootSpeed.paraAddKPH` | f32, km/h | +0x3c | +0x28 | live | `140815BE0` | What Kicking Power 99 adds against 40. Higher: strong takers stand out more. |
| `targetPoint.heightAdd` | f32, ball radii | +0x40 | +0x2c | live | `1408ABC30` | Margin under the bar. Higher: a human cannot aim as high. |
| `targetPoint.heightAddKeyConfig` | f32, ball radii | +0x44 | +0x30 | live | `1408ABF50` | The same with the other way of steering. |
| `targetPoint.widthAdd` | f32, ball radii | +0x48 | +0x34 | live | `1408ABC30` | Margin to the post. Higher: a human's penalties go less into the corner. |
| `targetPoint.widthAddKeyConfig` | f32, ball radii | +0x4c | +0x38 | live | `1408ABF50` | The same with the other way of steering. |

## Worth measuring

`shootSpeed.minKPH` 65 against 100 (penalties saved in a shoot-out).
