# pes15Test.o (constant_match.bin)

**What it governs.** Behind this name hides **how fast the power bar of a human player fills**, for every kind of kick. Besides that, the switches of the one against one that came with PES 2015.

**The strongest knobs**

1. `projectKick.gageSpeed.shoot`: seconds from the first touch of the button to a full bar for a shot.
2. `projectKick.gageSpeed.shortPass`, `.longPass`, `.throughPass`, `.cross`: the same for passes.
3. `projectKick.gageSpeed.fk...`: the same at dead balls.

**Traps**

- "Speed" is a **time in seconds**: a higher number makes the bar **slower**.
- 0 or less counts as "one step": full at once.
- The computer does not hold a button. For it the numbers only stretch the time it waits before a kick (`140A626F0`: 0.3 / value).
- `project1vs1.enable` is one switch for six different places. Off brings back older rules in all of them at once.
- The packed record is loaded by code that the copy protection runs in its own machine; the places of the values were worked out by hand from their order and size.

## The calculation

`1408AB9E0`, for the button that is held:

```
bar per step = 1 / (54 * gageSpeed)
kick                 in play            dead ball
short pass           shortPass          fkShortPass
lofted pass          longPass           fkLongPass
through ball         throughPass        fkThroughPass
shot                 shoot              fkShoot
cross                cross              cross
others               0.3 s (exe)        1 s for a throw-in or a keeper's kick (exe, which of them is not proven)
```

In words: at stock a full shot takes a quarter of a second, a full pass three tenths, a free kick about four tenths. Higher values are easier to dose and slower to play.

What the bar does then is in [shoot](shoot.md), [grounderpass](grounderpass.md), [flypass](flypass.md).

### One against one

```
enable on:   a defender's hold-up starts to press from pressCheckStepMoveDistance m, instead of 5 (exe)       140962250, 1409636D0
             a man ordered to take the ball over does not turn to a covering order                             14092A340, 140931C60, 1409CBF30
             the old pause after a lost duel is skipped                                                        140502190
loseNoDodgeFlag on:  a man who lost the ball less than 3 s ago does not get out of the way of the man who took it   14073B490, 140739190
decelerateThreshold: choice of one of the evading motions, compared as 0.23 - value                            14073AA20
```

## For the patch

Only `gageSpeed.cross` is changed, from 0.3 to 0.3051: a third of a step, not to be felt. For a bar that is easier to dose, `gageSpeed.shoot` 0.35.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `forceKickCommand` | u32 | +0x0 | +0x8 | no reader found | - | No reader found. |
| `forceKickMirror` | bool | +0x4 | +0xc | no reader found | - | No reader found. |
| `pad` | bool | +0xc | +0x30 | no reader found | - | No reader found. |
| `project1vs1.decelerateThreshold` | f32, share | +0x20 | +0x34 | live | `14073AA20` | Higher: that motion is chosen more often. What it looks like was not seen. |
| `project1vs1.enable` | bool, switch | +0x24 | +0x38 | live | `140502190`, `14092A340`, `140931C60`, `140962250`, `1409636D0`, `1409CBF30` | See above. |
| `project1vs1.loseNoDodgeFlag` | bool, switch | +0x25 | +0x39 | live | `140739190`, `14073B490` | See above. |
| `project1vs1.pressCheckStepMoveDistance` | f32, m | +0x28 | +0x3c | live | `140962250`, `1409636D0` | From this distance a man who holds up goes at the carrier. Lower: he waits longer. |
| `projectKick.gageDisp` | bool | +0x2c | +0x40 | no reader found | - | No reader found. |
| `projectKick.gageSpeed.cross` | f32, s | +0x30 | +0x44 | live | `1408AB9E0`, `140A626F0` | Time to fill the bar. Higher: slower bar. |
| `projectKick.gageSpeed.fkLongPass` | f32, s | +0x34 | +0x48 | live | `1408AB9E0` | as the row above |
| `projectKick.gageSpeed.fkShoot` | f32, s | +0x38 | +0x4c | live | `1408AB9E0` | as the row above |
| `projectKick.gageSpeed.fkShortPass` | f32, s | +0x3c | +0x50 | live | `1408AB9E0` | as the row above |
| `projectKick.gageSpeed.fkThroughPass` | f32, s | +0x40 | +0x54 | live | `1408AB9E0` | as the row above |
| `projectKick.gageSpeed.longPass` | f32, s | +0x44 | +0x58 | live | `1408AB9E0`, `140A626F0` | as the row above |
| `projectKick.gageSpeed.shoot` | f32, s | +0x48 | +0x5c | live | `1408AB9E0`, `140A626F0` | as the row above |
| `projectKick.gageSpeed.shortPass` | f32, s | +0x4c | +0x60 | live | `1408AB9E0`, `140A626F0` | as the row above |
| `projectKick.gageSpeed.throughPass` | f32, s | +0x50 | +0x64 | live | `1408AB9E0`, `140A626F0` | as the row above |
| `stopConcept` | bool, switch | +0x54 | +0x68 | live | `140579840` | On: no team moves at all, see [subConcept](subConcept.md). Off at stock. |
