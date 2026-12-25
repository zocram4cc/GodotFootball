# block.o (constant_player.bin)

**What it governs.** The outstretched leg or body in the way of a kick: until how long after the kick it may still be tried, and how far a man who is not pressing goes out of his way for it.

**The strongest knobs**

1. `press.checkDistShoot`: how near the line of the shot a defender must stand to throw himself in.
2. `press.checkDist`: the same for passes.
3. `touchAfterSec.normal`: how long after a kick blocks are still tried.

**Traps**

- The `press.*` values are for the men who do **not** press. A man who presses is not held back by them.
- The switches in `press.target` turn the **limit** on, not the block. `target.shoot` off: every man within 6.5 m of the line of a shot tries to block it. On: only within `checkDistShoot`.
  Turning them all on makes a team block less.
- So a low `checkDistShoot` means fewer blocked shots, not tighter defending.

## The calculation

`140A0B350`, first of all, each frame and man: no block at all with `exec` off, below a level of the computer, for a man who still waits out his reaction time, or within 0.2 s of his own team's kick.

`140A08EA0`:

```
free ball:   time since the kick < touchAfterSec.speedBall   if the ball is faster than 70 km/h  (55 for a man who guards the goal, against a shot)
                                 < touchAfterSec.normal      if slower
reach:       distance from the man to the nearest point of the ball's line that he can get to:  never more than 6.5 m
limit:       with press.enable, for a man without the order to press, if the kick is of a kind switched on in press.target:
             reach < checkDistShoot   for shots,   < checkDist   for the others
             checkArea 1: this limit holds only near his own penalty area; everywhere else he goes the 6.5 m
```

In words: a defender next to the shot sticks a leg out; one three metres off does so only if `checkDistShoot` lets him. A kick just struck by a man on the ball has rules of its own, in the exe: within 1.3 m of him, 3 m when
pressing, a third more for a shot.

## For the patch

Worked out from the code with the installed values. What it changes over a whole match is known only where this page says *measured*.

| installed | what the code makes of it | other values |
|---|---|---|
| `press.checkDistShoot` 0.9, `press.checkDist` 0.5, `press.target.*` all on | The switches turn a **limit** on: a man who does not press blocks a shot only within 0.9 m of him, a pass or cross only within 0.5 m. Fewer blocks than stock. | For more blocked shots: `checkDistShoot` above 3. For blocks against everything without a limit: the switches off. |
| `touchAfterSec.normal` 0.9, `.speedBall` 2 | He keeps trying for longer after the kick. It helps against slow balls and rebounds, not against the distance limit. |  |

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `exec` | bool, switch | +0x0 | +0x8 | live | `140A0B350` | Off: nobody blocks. |
| `press.checkArea` | u32, 0 or 1 | +0x20 | +0xc | live | `140A08EA0` | 1: the limit only near the own penalty area. |
| `press.checkDist` | f32, m | +0x24 | +0x10 | live | `140A08EA0` | How far a man who does not press goes to block a pass or a cross. Higher: more passes cut out. No effect beyond 6.5. |
| `press.checkDistShoot` | f32, m | +0x28 | +0x14 | live | `140A08EA0` | The same for a shot. Higher: more shots blocked. |
| `press.enable` | bool, switch | +0x2c | +0x18 | live | `140A08EA0` | Off: no limit but the 6.5 m, for all kicks. |
| `press.target.centering` | bool, switch | +0x10 | +0x19 | live | `140A08EA0` | On: the limit holds against crosses from the wing. |
| `press.target.longPass` | bool, switch | +0x11 | +0x1a | live | `140A08EA0` | On: it holds against long passes. |
| `press.target.shoot` | bool, switch | +0x12 | +0x1b | live | `140A08EA0` | On: it holds against shots, with `checkDistShoot`. |
| `press.target.shortPass` | bool, switch | +0x13 | +0x1c | live | `140A08EA0` | On: it holds against short passes already struck. |
| `press.target.shortPassForecast` | bool, switch | +0x14 | +0x1d | live | `140A08EA0` | On: it holds against short passes about to be struck. |
| `touchAfterSec.normal` | f32, s | +0x40 | +0x20 | live | `140A08EA0` | How long after a slower kick a block is still tried. Higher: more passes cut out late on their way. |
| `touchAfterSec.speedBall` | f32, s | +0x44 | +0x24 | live | `140A08EA0` | The same for a hard kick. |

## Worth measuring

`press.checkDistShoot` 0.9 against 3.0 (shots on goal per shot).
