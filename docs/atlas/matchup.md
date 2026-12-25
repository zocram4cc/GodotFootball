# matchup.o (constant_player.bin)

**What it governs.** Not known. The names would point to: how close and at which angle a defender goes at the carrier. That is no evidence. **We found no code that asks for this object**: not by number, not by name, and in the memory of a running match nobody but the table of all objects holds it.

**The strongest knobs:** none.

**What decides instead:** [tackle](tackle.md), [defenceCover](defenceCover.md) and the exe (docs/re/pes-re-press-eval.md).

## For the patch

11 of 12 values are changed, for defenders who go in from farther away and from the side. By all we know none of it reaches the match.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `adjustHardPressAngle` | f32 | +0x0 | +0x8 | no reader found | - | No reader found. |
| `adjustHardPressDist` | f32 | +0x4 | +0xc | no reader found | - | as the row above |
| `checkAngle_bodyAngle` | f32 | +0x8 | +0x10 | no reader found | - | as the row above |
| `checkAngle_pressPoint0` | f32 | +0xc | +0x14 | no reader found | - | as the row above |
| `checkAngle_pressPoint1` | f32 | +0x10 | +0x18 | no reader found | - | as the row above |
| `checkAngle_pressPoint2` | f32 | +0x14 | +0x1c | no reader found | - | as the row above |
| `checkAngle_target` | f32 | +0x18 | +0x20 | no reader found | - | as the row above |
| `checkContinueAngle` | f32 | +0x1c | +0x24 | no reader found | - | as the row above |
| `delayAutoClose` | bool | +0x20 | +0x28 | no reader found | - | as the row above |
| `pressContinueDist` | f32 | +0x24 | +0x2c | no reader found | - | as the row above |
| `pressDist` | f32 | +0x28 | +0x30 | no reader found | - | as the row above |
| `pressOneSideCutDist` | f32 | +0x2c | +0x34 | no reader found | - | as the row above |
