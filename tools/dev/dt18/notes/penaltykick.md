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

@fields
loopShootSpeed.speed | live | km/h | Speed of the chip. Higher: the angle stays, so it goes over the bar sooner.
shootSpeed.gageAddKPH | live | km/h | Added at full gauge. Higher: the gauge matters more.
shootSpeed.gageMax | live | gauge | From here on the gauge adds nothing more. Must stay above `gageMin`.
shootSpeed.gageMin | live | gauge | Up to here the gauge adds nothing.
shootSpeed.heightAddKPH | live | km/h | Added for a target just under the bar.
shootSpeed.minKPH | live | km/h | The floor of every penalty. Higher: keepers have less time at any gauge.
shootSpeed.paraAddGageMax | live | gauge | From here on Kicking Power counts in full. Must stay above `paraAddGageMin`.
shootSpeed.paraAddGageMin | live | gauge | Below it Kicking Power counts nothing.
shootSpeed.paraAddKPH | live | km/h | What Kicking Power 99 adds against 40. Higher: strong takers stand out more.
targetPoint.heightAdd | live | ball radii | Margin under the bar. Higher: a human cannot aim as high.
targetPoint.heightAddKeyConfig | live | ball radii | The same with the other way of steering.
targetPoint.widthAdd | live | ball radii | Margin to the post. Higher: a human's penalties go less into the corner.
targetPoint.widthAddKeyConfig | live | ball radii | The same with the other way of steering.
@end

## Worth measuring

`shootSpeed.minKPH` 65 against 100 (penalties saved in a shoot-out).
