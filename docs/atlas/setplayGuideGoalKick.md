# setplayGuideGoalKick.o (constant_match.bin)

**What it governs.** Almost nothing. It is fetched for goal kicks, while `goalKickMode` is 1; else the middle free kick object is taken, but the kick does not use what it holds.

**The one knob that works:** `speed.kickPowerParameter.debugParameter`. From 0 up it takes the place of **every** taker's Kicking Power at these
kicks, both teams. At stock it is -1: off.

**Trap.** All names here sound like the free kick's own tuning: speed, rise, side spin, back spin. Changing them changes no kick.

**Why, and what decides instead:** see [setplayGuideFreeKickNear](setplayGuideFreeKickNear.md); it holds for all five objects.

## For the patch

Worked out from the code with the installed values. What it changes over a whole match is known only where this page says *measured*.

| installed | what the code makes of it | other values |
|---|---|---|
| all changed values | **Nothing**: they are copied and never looked at. | The length of goal kicks is in [goalKick](goalKick.md). |

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `gage` | f32 | +0x0 | +0x8 | read, result unused | `140A502F0` | Copied, never used. |
| `rot.addBackSpin` | f32, degrees, m | +0x20 | +0xc | read, result unused | `140A502F0` | Goes into the two points nobody reads. |
| `rot.addHigh` | f32, degrees, m | +0x24 | +0x10 | read, result unused | `140A502F0` | as the row above |
| `rot.adjustDist.addValue` | f32, degrees, m | +0x10 | +0x14 | read, result unused | `140A502F0` | as the row above |
| `rot.adjustDist.distMax` | f32, degrees, m | +0x14 | +0x18 | read, result unused | `140A502F0` | as the row above |
| `rot.adjustDist.distMin` | f32, degrees, m | +0x18 | +0x1c | read, result unused | `140A502F0` | as the row above |
| `rot.adjustDist.enable` | bool, degrees, m | +0x1c | +0x20 | read, result unused | `140A502F0` | as the row above |
| `rot.base` | f32, degrees, m | +0x2c | +0x24 | read, result unused | `140A502F0` | as the row above |
| `rot.topSpinRot` | f32, degrees, m | +0x30 | +0x28 | read, result unused | `140A502F0` | as the row above |
| `speed.kickPowerParameter.debugParameter` | u32, ability points | +0x50 | +0x38 | read, no effect at stock | `140A502F0` | -1, stock: off. 0 to 99: the Kicking Power of every taker here. In `140816DB0`: `KP = clamp((value - 40) / 55)`, worth up to 7 km/h for a long ball and up to 20 km/h of the limit for a shot at goal. |
| `speed.addGage.addParaRate` | f32 | +0x40 | +0x2c | read, result unused | `140A502F0` | Copied, never used. The speeds are in the exe. |
| `speed.addGage.base` | f32 | +0x44 | +0x30 | read, result unused | `140A502F0` | as the row above |
| `speed.base` | f32 | +0x64 | +0x34 | read, result unused | `140A502F0` | as the row above |
| `speed.kickPowerParameter.max` | f32 | +0x54 | +0x3c | read, result unused | `140A502F0` | as the row above |
| `speed.kickPowerParameter.min` | f32 | +0x58 | +0x40 | read, result unused | `140A502F0` | as the row above |
| `speed.kickPowerParameter.mode` | u32 | +0x5c | +0x44 | read, result unused | `140A502F0` | as the row above |
| `spin.backSpin.base` | f32 | +0x70 | +0x48 | read, result unused | `140A502F0` | Copied, never used. The spin is computed in `14081CBE0` with numbers of the exe. |
| `spin.backSpin.paraRate` | f32 | +0x74 | +0x4c | read, result unused | `140A502F0` | as the row above |
| `spin.sideSpin.base` | f32 | +0x80 | +0x50 | read, result unused | `140A502F0` | as the row above |
| `spin.sideSpin.paraRate` | f32 | +0x84 | +0x54 | read, result unused | `140A502F0` | as the row above |
| `spin.sideSpin.reverse` | f32 | +0x88 | +0x58 | read, result unused | `140A502F0` | as the row above |
| `spin.topSpin.base` | f32 | +0x90 | +0x5c | read, result unused | `140A502F0` | as the row above |
| `spin.topSpin.paraRate` | f32 | +0x94 | +0x60 | read, result unused | `140A502F0` | as the row above |
