# lineBreak.o (constant_team.bin)

**What it governs.** Not known. The name would point to: the run that breaks the last line. That is no evidence. **We found no code that asks for this object**: not by number, not by name, and in the memory of a running match nobody but the table of all objects holds it.

**The strongest knobs:** none.

**What decides instead:** the chance run, see [spaceRun](spaceRun.md), and [diagonalRun](diagonalRun.md).

**The run itself never happens.** The exe has a line break run (`0x20`), but its "who may" answers nobody and nothing else starts it ([selectorVision](selectorVision.md#why-two-of-them-do-nothing)). Neither its worth nor its stop test (`0x1406127A0`, `0x140612830`) asks for this object.

## For the patch

Nothing here changes anything, and `offerNum_lineBreak` in [selectorVision](selectorVision.md) does not either.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `checkAreaScore` | u32 | +0x0 | +0x8 | no reader found | - | No reader found. |
| `checkAreaScore_lineBreaker` | u32 | +0x4 | +0xc | no reader found | - | as the row above |
| `checkBodyAngleEyesOff` | f32 | +0x8 | +0x10 | no reader found | - | as the row above |
| `checkBodyAngleEyesOff_lineBreaker` | f32 | +0xc | +0x14 | no reader found | - | as the row above |
| `checkBodyAnglePullAway` | f32 | +0x10 | +0x18 | no reader found | - | as the row above |
| `checkBodyAnglePullAway_lineBreaker` | f32 | +0x14 | +0x1c | no reader found | - | as the row above |
| `checkDistEyesOff` | f32 | +0x18 | +0x20 | no reader found | - | as the row above |
| `checkDistEyesOff_lineBreaker` | f32 | +0x1c | +0x24 | no reader found | - | as the row above |
| `checkInterceptScore` | u32 | +0x20 | +0x28 | no reader found | - | as the row above |
| `checkInterceptScore_lineBreaker` | u32 | +0x24 | +0x2c | no reader found | - | as the row above |
| `checkSideAngleEyesOff` | f32 | +0x28 | +0x30 | no reader found | - | as the row above |
| `checkSideAngleEyesOff_lineBreaker` | f32 | +0x2c | +0x34 | no reader found | - | as the row above |
| `searchCount` | u32 | +0x30 | +0x38 | no reader found | - | as the row above |
| `searchCount_lineBreaker` | u32 | +0x34 | +0x3c | no reader found | - | as the row above |
