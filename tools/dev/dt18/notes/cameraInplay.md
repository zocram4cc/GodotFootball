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

@fields
cameraMoveAreaSize.isCustomize | live | switch | Off at stock.
cameraMoveAreaSize.* | gated | share | Only with the switch, and only for Dynamic Wide.
cameraMoveMarginTime.isCustomize | live | switch | Off at stock.
cameraMoveMarginTime.* | gated | steps | Only with the switch, and only for Dynamic Wide.
dropPointDispFast.isEnable | live | switch | See above.
dropPointDispFast.passDistFly | live | m | Lofted passes from here on.
dropPointDispFast.passDistGrounder | live | m | Ground passes from here on.
isTargetKeepPlayerEnable | live | switch | Off at stock.
newWideCamera.ballZRangeMarginUnder | live | m | See above.
newWideCamera.ballZRangeMarginUpper | live | m | See above.
newWideCamera.paramMax.isCustomize | live | switch | Off: the exe's own table.
newWideCamera.paramMax.paramTable.isCustomize | live | switch | The same.
newWideCamera.paramMax.paramTable.Fov | live | degrees | Lens. Lower: closer.
newWideCamera.paramMax.paramTable.LookY | live | m | Height it looks at.
newWideCamera.paramMax.paramTable.Mani | live | number | How strongly it turns after the ball (not proven).
newWideCamera.paramMax.paramTable.PosY | live | share | Height.
newWideCamera.paramMax.paramTable.PosZ | live | m | Distance.
newWideCamera.paramMax.paramTable.X_limit | live | m | How far along the pitch it goes.
newWideCamera.paramMin.paramTable.LookY | live | m | The same for the other end.
newWideCamera.paramMin.paramTable.Mani | live | number | The same.
newWideCamera.paramMin.paramTable.X_limit | live | m | The same.
* | dead | | No reader found.
@end
