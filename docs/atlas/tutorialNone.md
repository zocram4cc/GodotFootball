# tutorialNone.o (constant_tutorial.bin)

**What it governs.** The training exercises: where men, cones and panels stand, how many points give bronze, silver and gold, when an exercise is failed. **Nothing in a match.** This page stands for all 28 tables of `constant_tutorial.bin` and `constant_tutorialConsole.bin`, one for each exercise, all with the same fields.

**The strongest knobs:** `gradeBronze`, `gradeSilver`, `gradeGold`, and `limitiTime`.

**Trap.** `intValue01` to `10` and `floatValue01` to `10` mean something else in each exercise.

## Who reads it

The exercise that runs asks for its table by a number (`140A42F40`) and keeps the pointer; `1404C9D10` (grades, time, `intValue...`) and `142175020` (kind of panel) are the readers found. The others are surely read through the kept pointer; as they concern no match, that was not followed.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `gradeBronze` | u32, points | ? | +0xd38 | live | `1404C9D10` | Points for the medal. |
| `gradeGold` | u32, points | ? | +0xd3c | live | `1404C9D10` | as the row above |
| `gradeSilver` | u32, points | ? | +0xd40 | live | `1404C9D10` | as the row above |
| `intValue01` | u32 | ? | +0xd44 | live | `1404C9D10` | Depends on the exercise. |
| `intValue02` | u32 | ? | +0xd48 | live | `1404C9D10` | as the row above |
| `intValue03` | u32 | ? | +0xd4c | live | `1404C9D10` | as the row above |
| `intValue04` | u32 | ? | +0xd50 | live | `1404C9D10` | as the row above |
| `intValue05` | u32 | ? | +0xd54 | live | `1404C9D10` | as the row above |
| `intValue06` | u32 | ? | +0xd58 | live | `1404C9D10` | as the row above |
| `intValue07` | u32 | ? | +0xd5c | live | `1404C9D10` | as the row above |
| `intValue08` | u32 | ? | +0xd60 | live | `1404C9D10` | as the row above |
| `intValue09` | u32 | ? | +0xd64 | live | `1404C9D10` | as the row above |
| `intValue10` | u32 | ? | +0xd68 | live | `1404C9D10` | as the row above |
| `limitiTime` | u32, s | ? | +0xd74 | live | `1404C9D10` | Time allowed. |
| `panelType` | u32, number | ? | +0x13e8 | live | `142175020` | Kind of the target panels. |
| `coneData[0..59].posX` | f32 | ? | +0x1e8+0x30i | not explained yet | - | Not followed, see above. |
| `coneData[0..59].posZ` | f32 | ? | +0x1ec+0x30i | not explained yet | - | as the row above |
| `coneData[0..59].radius` | f32 | ? | +0x1f0+0x30i | not explained yet | - | as the row above |
| `failureDemoTime` | u32 | ? | +0xd08 | not explained yet | - | as the row above |
| `failureWaitTime` | u32 | ? | +0xd0c | not explained yet | - | as the row above |
| `floatValue01` | f32 | ? | +0xd10 | not explained yet | - | as the row above |
| `floatValue02` | f32 | ? | +0xd14 | not explained yet | - | as the row above |
| `floatValue03` | f32 | ? | +0xd18 | not explained yet | - | as the row above |
| `floatValue04` | f32 | ? | +0xd1c | not explained yet | - | as the row above |
| `floatValue05` | f32 | ? | +0xd20 | not explained yet | - | as the row above |
| `floatValue06` | f32 | ? | +0xd24 | not explained yet | - | as the row above |
| `floatValue07` | f32 | ? | +0xd28 | not explained yet | - | as the row above |
| `floatValue08` | f32 | ? | +0xd2c | not explained yet | - | as the row above |
| `floatValue09` | f32 | ? | +0xd30 | not explained yet | - | as the row above |
| `floatValue10` | f32 | ? | +0xd34 | not explained yet | - | as the row above |
| `isContinuousTimer` | bool | ? | +0xd6c | not explained yet | - | as the row above |
| `isCursorFix` | bool | ? | +0xd6d | not explained yet | - | as the row above |
| `isFoulEnd` | bool | ? | +0xd6e | not explained yet | - | as the row above |
| `isLineOutEnd` | bool | ? | +0xd6f | not explained yet | - | as the row above |
| `isOppGoalEnd` | bool | ? | +0xd70 | not explained yet | - | as the row above |
| `isPylonEnd` | bool | ? | +0xd71 | not explained yet | - | as the row above |
| `isSetBallMode` | bool | ? | +0xd72 | not explained yet | - | as the row above |
| `isTimeoutEnd` | bool | ? | +0xd73 | not explained yet | - | as the row above |
| `looseBallLimitDistance` | f32 | ? | +0xd78 | not explained yet | - | as the row above |
| `looseBallLimitSpeed` | f32 | ? | +0xd7c | not explained yet | - | as the row above |
| `looseBallTime` | u32 | ? | +0xd80 | not explained yet | - | as the row above |
| `maxContinueCount` | u32 | ? | +0xdc8 | not explained yet | - | as the row above |
| `nowConeCount` | u32 | ? | +0xdcc | not explained yet | - | as the row above |
| `nowPanelCount` | u32 | ? | +0xdd0 | not explained yet | - | as the row above |
| `objectData[0..15].isTarget` | bool | ? | +0xdd8+0x58i | not explained yet | - | as the row above |
| `objectData[0..15].posX` | f32 | ? | +0xe00+0x58i | not explained yet | - | as the row above |
| `objectData[0..15].posZ` | f32 | ? | +0xe04+0x58i | not explained yet | - | as the row above |
| `objectData[0..15].rotation` | f32 | ? | +0xe08+0x58i | not explained yet | - | as the row above |
| `panelData[0..8].height` | f32 | ? | +0x1358+0x10i | not explained yet | - | as the row above |
| `panelData[0..8].posX` | f32 | ? | +0x135c+0x10i | not explained yet | - | as the row above |
| `panelData[0..8].posY` | f32 | ? | +0x1360+0x10i | not explained yet | - | as the row above |
| `panelData[0..8].width` | f32 | ? | +0x1364+0x10i | not explained yet | - | as the row above |
| `playerData[0..39].playerNo` | u32 | ? | +0x13ec+0x14i | not explained yet | - | as the row above |
| `playerData[0..39].setupNo` | u32 | ? | +0x13f0+0x14i | not explained yet | - | as the row above |
| `playerData[0..39].startPosX` | f32 | ? | +0x13f4+0x14i | not explained yet | - | as the row above |
| `playerData[0..39].startPosZ` | f32 | ? | +0x13f8+0x14i | not explained yet | - | as the row above |
| `playerData[0..39].startRot` | f32 | ? | +0x13fc+0x14i | not explained yet | - | as the row above |
| `playersAction` | u32 | ? | +0x170c | not explained yet | - | as the row above |
| `runningPlayerNo` | u32 | ? | +0x1730 | not explained yet | - | as the row above |
| `setupCount` | u32 | ? | +0x1734 | not explained yet | - | as the row above |
| `startBallPlayerNo` | u32 | ? | +0x1738 | not explained yet | - | as the row above |
| `startPlayerBallOffset` | f32 | ? | +0x173c | not explained yet | - | as the row above |
| `startPlayerNo` | u32 | ? | +0x1740 | not explained yet | - | as the row above |
| `successDemoTime` | u32 | ? | +0x1744 | not explained yet | - | as the row above |
| `successWaitTime` | u32 | ? | +0x1748 | not explained yet | - | as the row above |
| `takingBallTime` | u32 | ? | +0x174c | not explained yet | - | as the row above |
