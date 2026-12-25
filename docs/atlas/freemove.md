# freemove.o (constant_player.bin)

**What it governs.** How a man without the ball moves: whether he turns and runs or steps backwards and sideways with his eyes on the ball, and
how far he leans in a curve.

**The strongest knobs**

1. `stepMoveFront.distBase`: up to what distance from the ball a man who has to go back does so facing it.
2. `delayAreaAutoStep`: whether a defender who holds up the carrier steps by himself.
3. `defaultSpeedJog`: turns running into jogging for ordered moves.

**Traps**

- `distBase` counts only for going **back**, more than 105 degrees off the way to the ball. Forwards and to the side the exe decides by angle alone.
- `stepMoveFront.distAdjust` is **without effect**: the code multiplies its value by 0. Neither `enable` nor `value` nor the two speeds change anything.
- `runLoopBank.*` is looks only. It leans the body, not the path.
- The speeds are in the exe: walk 5, jog 11, run 16, sprint 28 km/h as orders, before abilities (`140519550`).

## The calculation

### Step or run, `14094F790`

Asked each frame for a man with an order to move and the ball elsewhere.

```
front = angle between his way and the way he should face;      d = distance to the ball
steps facing the ball if   front < 67.5 (and the ball less than 45 degrees off)
                    or     front > 105  and  d <= distBase
                    or     front < 115  and  delayAreaAutoStep  and he stands between carrier and goal
else he turns and runs
mode 1: d is the way to his place;  mode 2: d is measured from a point the AI sets;  any other: from the ball
```

In words: near the ball a man backs off with his eyes on it, farther away he turns his back and runs. Higher `distBase`: defenders drop off facing the play for
longer, slower but ready.

### Leaning into the curve, `1406CBC10`

```
lean = limit * clamp(turn rate / rotYLimMax) * (0.8 .. 1 by speed),   reached within half a second        limitBankLower: legs, limitBankUpper: chest
```

In words: the sharper and faster the curve, the more he leans.

## For the patch

Worked out from the code with the installed values. What it changes over a whole match is known only where this page says *measured*.

| installed | what the code makes of it | other values |
|---|---|---|
| `runLoopBank.limitBankLower` 42 | Legs lean twice as far in a bend. Looks only. |  |
| `stepMoveFront.distBase` 11.1 | Defenders drop back facing the ball for one metre more. |  |
| `stepMoveFront.distAdjust.ballSpeedKphMin` 10 | **Nothing**: multiplied by 0. |  |

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `defaultSpeedJog` | bool, switch | +0x0 | +0x8 | live | `140519550` | On: men with an order to walk, jog or run all jog at 11 km/h. Off: they run at 16 km/h unless the stick is pushed less than 0.7. |
| `delayAreaAutoStep` | bool, switch | +0x1 | +0x9 | live | `14094F790` | On: a defender between carrier and goal steps without being told to. |
| `freeMoveStopDist` | f32 | +0x4 | +0xc | no reader found | - | No reader found. |
| `runLoopBank.limitBankLower` | f32, degrees | +0x20 | +0x10 | live | `1406CBC10` | Lean of the lower body. Looks only. |
| `runLoopBank.limitBankUpper` | f32, degrees | +0x24 | +0x14 | live | `1406CBC10` | Lean of the upper body. Looks only. |
| `runLoopBank.rotYLimMax` | f32, degrees a second | +0x28 | +0x18 | live | `1406CBC10` | Turn at which the lean is full. Lower: he leans earlier. |
| `runTurnOn` | u32 | +0xc | +0x1c | no reader found | - | No reader found. |
| `stepMoveFront.distAdjust.ballSpeedKphMax` | f32 | +0x30 | +0x20 | no reader found | - | No reader found. |
| `stepMoveFront.distAdjust.ballSpeedKphMin` | f32 | +0x34 | +0x24 | read, result unused | `14094F790` | Read, multiplied by 0. |
| `stepMoveFront.distAdjust.enable` | bool | +0x38 | +0x28 | read, result unused | `14094F790` | as the row above |
| `stepMoveFront.distAdjust.value` | f32 | +0x3c | +0x2c | read, result unused | `14094F790` | as the row above |
| `stepMoveFront.distBase` | f32, m | +0x44 | +0x30 | live | `14094F790` | Up to here he goes back facing the ball. Higher: farther. |
| `stepMoveFront.mode` | u32, 0, 1, 2 | +0x48 | +0x34 | live | `14094F790` | What the distance is measured from. |
| `stepMoveSpeed` | u32, switch | +0x14 | +0x38 | read, no effect at stock | `14094F790` | 1, stock: nothing. 0: a man who steps is held to 11 km/h. |

## Worth measuring

`stepMoveFront.distBase` 11 against 30 (how close attackers get before a defender faces them).
