# contact.o (constant_player.bin)

**What it governs.** What a collision does to a man: nothing, a stumble or a fall. It works from two measures: how far the other has pushed his body out of its motion (m), and
how fast the two came together (km/h). There is no chance in it.

**The strongest knobs**

1. `speed_mid_to_max` and `speed_min_to_mid`: from which closing speed on contacts knock over at all.
2. The `..._by_tackle` and `..._by_sliding` values: how easily tackled men go down.
3. `forced_large_speed`: from which speed a hit on the body always counts as the largest push.

**Traps**

- "min", "mid" and "max" are **steps of the push**, not limits: `min_to_mid` is where the small one ends and the middle one begins.
- "upper" is the body, "lower" the legs. The body values are smaller by nature: a push of 0.2 m there is a lot.
- There is no `upper_..._by_sliding`. A slide that hits the body uses the plain body values.
- Two men who are both just running **never** knock each other over, whatever these values say; and under 10 km/h of relative speed mostly nothing happens. These are two of nine
  exceptions in the exe that come after the table and set it to nothing.
- `back_charge_forced_falldown` is off at stock: a fall for every tackle from behind is built in and not used.

## The calculation

`140842D20`, for each pair that touches (docs/re/pes-re-contact.md 1.3 to 1.6):

```
push:   small  up to min_to_mid,  middle  up to mid_to_max,  large  beyond          with the values for the part hit and for a tackle, a slide or neither
speed:  slow   up to speed_min_to_mid,  middle  up to speed_mid_to_max,  fast  beyond
a hit on the body faster than forced_large_speed:  push = large
```

| | slow | middle | fast |
|---|---|---|---|
| small | nothing | stumble | fall |
| middle | light stumble | stumble | fall |
| large | stumble | fall | fall |

In words: at high closing speed the size of the push hardly matters; at low speed only a large one makes a man stumble. Raising the two speeds keeps men on their feet.

The exe changes the values before the comparison: all five times 1.25 (`forced_large_speed` 2.25) for a man in the middle of a kick or a dodge; times 1.5 for one who is just pushing
free; almost 0 for a frontal standing tackle; and its own small values for a man who runs into a keeper at the ball. A carrier who has been held up for 2 to 4 s by an opponent's body, by the
difference of their Physical Contact, stumbles at the next touch.

### Falls by the push alone, `140844540`

Any part of the body pushed farther than the fitting `ragdoll_falldown_size_...` makes him fall, whatever the speed: the body, the feet, a man in the air, a man who is tackling himself.

## For the patch

Worked out from the code with the installed values. What it changes over a whole match is known only where this page says *measured*.

| installed | what the code makes of it | other values |
|---|---|---|
| `speed_min_to_mid` 36, `speed_mid_to_max` 42 | Men hardly stumble below a closing speed of 36 km/h and fall by speed alone only from 42. Two sprinters who meet head on reach that; most contacts of a match do not. Fewer falls. | Stock is 16 and 24; 24 and 34 lie in the middle. |
| `forced_large_speed` 88 | Two men must close in at 88 km/h for it to count. How often that happens was not measured. |  |

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `back_charge_forced_falldown` | bool, switch | +0x0 | +0x8 | live | `140844540` | On: a tackle, a slide or a keeper's save from behind (more than 135 degrees) always brings him down. |
| `forced_large_speed` | f32, km/h | +0x4 | +0xc | live | `140842D20` | Closing speed from which a hit on the body counts as large. Higher: fewer falls from sheer pace. |
| `lower_size_mid_to_max` | f32, m | +0x8 | +0x10 | live | `140842D20` | Push on the legs from which it is large. Higher: fewer falls. |
| `lower_size_mid_to_max_by_sliding` | f32, m | +0xc | +0x14 | live | `140842D20` | The same by a slide. |
| `lower_size_mid_to_max_by_tackle` | f32, m | +0x10 | +0x18 | live | `140842D20` | The same by a standing tackle. |
| `lower_size_min_to_mid` | f32, m | +0x14 | +0x1c | live | `140842D20` | Push on the legs from which it is middle. Higher: fewer stumbles. |
| `lower_size_min_to_mid_by_sliding` | f32, m | +0x18 | +0x20 | live | `140842D20` | The same by a slide. |
| `lower_size_min_to_mid_by_tackle` | f32, m | +0x1c | +0x24 | live | `140842D20` | The same by a standing tackle. |
| `ragdoll_falldown_size_jump` | f32, m | +0x20 | +0x28 | live | `140844540` | Push that always brings down a man in a jump or a kick with a flight. |
| `ragdoll_falldown_size_normal_body` | f32, m | +0x24 | +0x2c | live | `140844540` | The same for the body of any other. |
| `ragdoll_falldown_size_normal_foot` | f32, m | +0x28 | +0x30 | live | `140844540` | The same for his feet. |
| `ragdoll_falldown_size_tackle` | f32, m | +0x2c | +0x34 | live | `140844540` | The same for one who is tackling. Higher than the body's: tacklers keep their feet more easily. |
| `speed_mid_to_max` | f32, km/h | +0x30 | +0x38 | live | `140842D20` | Closing speed from which every contact in the table is a fall. The strongest value of the page. |
| `speed_min_to_mid` | f32, km/h | +0x34 | +0x3c | live | `140842D20` | Closing speed from which every contact is at least a stumble. |
| `upper_size_mid_to_max` | f32, m | +0x38 | +0x40 | live | `140842D20` | Push on the body from which it is large. For slides too. |
| `upper_size_mid_to_max_by_tackle` | f32, m | +0x3c | +0x44 | live | `140842D20` | The same by a standing tackle. |
| `upper_size_min_to_mid` | f32, m | +0x40 | +0x48 | live | `140842D20` | Push on the body from which it is middle. For slides too. |
| `upper_size_min_to_mid_by_tackle` | f32, m | +0x44 | +0x4c | live | `140842D20` | The same by a standing tackle. |

## Measured already

docs/re/pes-re-contact.md, a match with raised speeds (42 and 36): of 44 stumbles and falls the fastest had a closing speed of 28.8 km/h. So none of them came from the speed columns; all came from
the push or from the special rules.

## Worth measuring

`speed_min_to_mid` and `speed_mid_to_max` 36 and 42 against 16 and 24 (stumbles, falls and fouls per match).
