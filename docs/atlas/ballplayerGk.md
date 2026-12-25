# ballplayerGk.o (constant_player.bin)

**What it governs.** Not known. The names would point to: what the computer's keeper does with the ball in his hands: throw, kick long, clear, and how long he waits. That is no evidence. **We found no code that asks for this object**: not by number, not by name, and in the memory of a running match nobody but the table of all objects holds it.

**The strongest knobs:** none.

**What decides instead:** the exe, docs/re/pes-re-goalkeeper.md; how long he holds the ball is in [gk](gk.md).

## For the patch

Seven values are changed, for a keeper who plays out sooner and shorter. By all we know nothing of it reaches the match.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `ClearInfo.enemyDist` | f32 | +0x10 | +0x8 | no reader found | - | No reader found. |
| `ClearInfo.forceKickTime` | f32 | +0x14 | +0xc | no reader found | - | as the row above |
| `LongPassInfo.forceEnemyDist` | f32 | +0x20 | +0x10 | no reader found | - | as the row above |
| `LongPassInfo.forceKickTime` | f32 | +0x24 | +0x14 | no reader found | - | as the row above |
| `LongPassInfo.limitLineFromPenaltyLine` | f32 | +0x28 | +0x18 | no reader found | - | as the row above |
| `LongPassInfo.rangeFar` | f32 | +0x2c | +0x1c | no reader found | - | as the row above |
| `LongPassInfo.rangeNear` | f32 | +0x30 | +0x20 | no reader found | - | as the row above |
| `ShortPassInfo.courseCheckWidth` | f32 | +0x40 | +0x24 | no reader found | - | as the row above |
| `ShortPassInfo.passAngleSubMax` | f32 | +0x44 | +0x28 | no reader found | - | as the row above |
| `ShortPassInfo.passDistMax` | f32 | +0x48 | +0x2c | no reader found | - | as the row above |
| `ShortPassInfo.rangeFar` | f32 | +0x4c | +0x30 | no reader found | - | as the row above |
| `ShortPassInfo.rangeNear` | f32 | +0x50 | +0x34 | no reader found | - | as the row above |
| `ShortPassInfo.targetFreeDist` | f32 | +0x54 | +0x38 | no reader found | - | as the row above |
| `limitLineFromPenaltyLine` | f32 | +0xc | +0x3c | no reader found | - | as the row above |
