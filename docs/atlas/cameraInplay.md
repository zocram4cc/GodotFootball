# cameraInplay.o (constant_match.bin)

**What it governs.** The camera setting **Dynamic Wide** only: how high, how far and with which lens it stands, with the ball on the far and on the near side. No other camera setting reads it.

**The strongest knobs**

1. `newWideCamera.paramMax.paramTable.PosZ`: how far away it stands.
2. `newWideCamera.paramMax.paramTable.PosY`: how high.
3. `newWideCamera.paramMax.paramTable.Fov`: the angle of the lens.

**Traps**

- 37 of 60 values have no reader. Of the second table, `paramMin`, only `LookY`, `Mani` and `X_limit` are read; `Fov`, `PosY` and `PosZ` for that end are **in the exe**: 28.7 degrees, 0.45 and 35.4.
- `relayParam` and `aiDebugCamera` have no reader.
- `height` and `distance` are not read either. The sliders of the game's menu do that part: they pull the table towards other numbers of the exe.

## The calculation

`1408A1A70`:

```
u     = 0 with the ball ballZRangeMarginUnder or more towards the camera,  1 with it ballZRangeMarginUpper or more away
value = paramMax value + (paramMin value or the exe's number - paramMax value) * u
Fov, PosY of paramMax are first drawn towards 18 degrees and 0.52 by the menu's zoom and height
```

In words: `paramMax` is the camera for one side of the pitch, `paramMin` for the other; in between it glides.

`1408A2180`, for all in-play cameras but mostly behind switches that are off at stock:

```
cameraMoveAreaSize.isCustomize:     how far the ball may move from the middle of the picture before the camera follows (x, z)
cameraMoveMarginTime.isCustomize:   after how many steps it follows, and over how many it eases in
dropPointDispFast.isEnable:         for a pass longer than passDistFly or passDistGrounder it looks ahead to where the ball comes down
isTargetKeepPlayerEnable:           it keeps the man in the picture rather than the ball
```

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `cameraMoveAreaSize.isCustomize` | bool, switch | +0x30 | +0x18 | live | `1408A2180` | Off at stock. |
| `cameraMoveAreaSize.x` | f32, share | +0x34 | +0x1c | read, no effect at stock | `1408A2180` | Only with the switch, and only for Dynamic Wide. |
| `cameraMoveAreaSize.z` | f32, share | +0x38 | +0x20 | read, no effect at stock | `1408A2180` | as the row above |
| `cameraMoveMarginTime.isCustomize` | bool, switch | +0x40 | +0x24 | live | `1408A2180` | Off at stock. |
| `cameraMoveMarginTime.mergetime` | f32, steps | +0x44 | +0x28 | read, no effect at stock | `1408A2180` | Only with the switch, and only for Dynamic Wide. |
| `cameraMoveMarginTime.movetime` | f32, steps | +0x48 | +0x2c | read, no effect at stock | `1408A2180` | as the row above |
| `dropPointDispFast.isEnable` | bool, switch | +0x58 | +0x38 | live | `1408A2180` | See above. |
| `dropPointDispFast.passDistFly` | f32, m | +0x5c | +0x3c | live | `1408A2180` | Lofted passes from here on. |
| `dropPointDispFast.passDistGrounder` | f32, m | +0x60 | +0x40 | live | `1408A2180` | Ground passes from here on. |
| `isTargetKeepPlayerEnable` | bool, switch | +0x10 | +0x48 | live | `1408A2180` | Off at stock. |
| `newWideCamera.ballZRangeMarginUnder` | f32, m | +0x140 | +0x4c | live | `1408A1A70` | See above. |
| `newWideCamera.ballZRangeMarginUpper` | f32, m | +0x144 | +0x50 | live | `1408A1A70` | See above. |
| `newWideCamera.paramMax.isCustomize` | bool, switch | +0xa8 | +0x60 | live | `1408A1A70` | Off: the exe's own table. |
| `newWideCamera.paramMax.paramTable.isCustomize` | bool, switch | +0x94 | +0x88 | live | `1408A1A70` | The same. |
| `newWideCamera.paramMax.paramTable.Fov` | f32, degrees | +0x70 | +0x64 | live | `1408A1A70` | Lens. Lower: closer. |
| `newWideCamera.paramMax.paramTable.LookY` | f32, m | +0x74 | +0x68 | live | `1408A1A70` | Height it looks at. |
| `newWideCamera.paramMax.paramTable.Mani` | f32, number | +0x78 | +0x6c | live | `1408A1A70` | How strongly it turns after the ball (not proven). |
| `newWideCamera.paramMax.paramTable.PosY` | f32, share | +0x80 | +0x74 | live | `1408A1A70` | Height. |
| `newWideCamera.paramMax.paramTable.PosZ` | f32, m | +0x84 | +0x78 | live | `1408A1A70` | Distance. |
| `newWideCamera.paramMax.paramTable.X_limit` | f32, m | +0x88 | +0x7c | live | `1408A1A70` | How far along the pitch it goes. |
| `newWideCamera.paramMin.paramTable.LookY` | f32, m | +0xb4 | +0x9c | live | `1408A1A70` | The same for the other end. |
| `newWideCamera.paramMin.paramTable.Mani` | f32, number | +0xb8 | +0xa0 | live | `1408A1A70` | The same. |
| `newWideCamera.paramMin.paramTable.X_limit` | f32, m | +0xc8 | +0xb0 | live | `1408A1A70` | The same. |
| `aiDebugCamera.cameraY` | f32 | +0x20 | +0x8 | no reader found | - | No reader found. |
| `aiDebugCamera.cameraZ` | f32 | +0x24 | +0xc | no reader found | - | as the row above |
| `aiDebugCamera.isEnable` | bool | +0x28 | +0x10 | no reader found | - | as the row above |
| `aiDebugCamera.lookAtZ` | f32 | +0x2c | +0x14 | no reader found | - | as the row above |
| `dropPointDispFast.afterKickTime` | f32 | +0x50 | +0x30 | no reader found | - | as the row above |
| `dropPointDispFast.decelerateRate` | f32 | +0x54 | +0x34 | no reader found | - | as the row above |
| `dropPointDispFast.isGrounderEnable` | bool | +0x59 | +0x39 | no reader found | - | as the row above |
| `dropPointDispFast.speedLimit` | f32 | +0x64 | +0x44 | no reader found | - | as the row above |
| `newWideCamera.isEnable` | bool | +0x148 | +0x54 | no reader found | - | as the row above |
| `newWideCamera.paramMax.distance` | f32 | +0xa0 | +0x58 | no reader found | - | as the row above |
| `newWideCamera.paramMax.height` | f32 | +0xa4 | +0x5c | no reader found | - | as the row above |
| `newWideCamera.paramMax.paramTable.Pan` | f32 | +0x7c | +0x70 | no reader found | - | as the row above |
| `newWideCamera.paramMax.paramTable.Z_max` | f32 | +0x8c | +0x80 | no reader found | - | as the row above |
| `newWideCamera.paramMax.paramTable.Z_min` | f32 | +0x90 | +0x84 | no reader found | - | as the row above |
| `newWideCamera.paramMin.distance` | f32 | +0xe0 | +0x8c | no reader found | - | as the row above |
| `newWideCamera.paramMin.height` | f32 | +0xe4 | +0x90 | no reader found | - | as the row above |
| `newWideCamera.paramMin.isCustomize` | bool | +0xe8 | +0x94 | no reader found | - | as the row above |
| `newWideCamera.paramMin.paramTable.Fov` | f32 | +0xb0 | +0x98 | no reader found | - | as the row above |
| `newWideCamera.paramMin.paramTable.Pan` | f32 | +0xbc | +0xa4 | no reader found | - | as the row above |
| `newWideCamera.paramMin.paramTable.PosY` | f32 | +0xc0 | +0xa8 | no reader found | - | as the row above |
| `newWideCamera.paramMin.paramTable.PosZ` | f32 | +0xc4 | +0xac | no reader found | - | as the row above |
| `newWideCamera.paramMin.paramTable.Z_max` | f32 | +0xcc | +0xb4 | no reader found | - | as the row above |
| `newWideCamera.paramMin.paramTable.Z_min` | f32 | +0xd0 | +0xb8 | no reader found | - | as the row above |
| `newWideCamera.paramMin.paramTable.isCustomize` | bool | +0xd4 | +0xbc | no reader found | - | as the row above |
| `newWideCamera.relayParam.distance` | f32 | +0x120 | +0xc0 | no reader found | - | as the row above |
| `newWideCamera.relayParam.height` | f32 | +0x124 | +0xc4 | no reader found | - | as the row above |
| `newWideCamera.relayParam.isEnable` | bool | +0x128 | +0xc8 | no reader found | - | as the row above |
| `newWideCamera.relayParam.paramTable.Fov` | f32 | +0xf0 | +0xcc | no reader found | - | as the row above |
| `newWideCamera.relayParam.paramTable.LookY` | f32 | +0xf4 | +0xd0 | no reader found | - | as the row above |
| `newWideCamera.relayParam.paramTable.Mani` | f32 | +0xf8 | +0xd4 | no reader found | - | as the row above |
| `newWideCamera.relayParam.paramTable.Pan` | f32 | +0xfc | +0xd8 | no reader found | - | as the row above |
| `newWideCamera.relayParam.paramTable.PosY` | f32 | +0x100 | +0xdc | no reader found | - | as the row above |
| `newWideCamera.relayParam.paramTable.PosZ` | f32 | +0x104 | +0xe0 | no reader found | - | as the row above |
| `newWideCamera.relayParam.paramTable.X_limit` | f32 | +0x108 | +0xe4 | no reader found | - | as the row above |
| `newWideCamera.relayParam.paramTable.Z_max` | f32 | +0x10c | +0xe8 | no reader found | - | as the row above |
| `newWideCamera.relayParam.paramTable.Z_min` | f32 | +0x110 | +0xec | no reader found | - | as the row above |
| `newWideCamera.relayParam.relayBallPosZ` | f32 | +0x130 | +0xf0 | no reader found | - | as the row above |
