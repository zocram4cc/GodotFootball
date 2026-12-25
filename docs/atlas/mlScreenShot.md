# mlScreenShot.o (constant_match.bin)

**What it governs.** The still pictures of a match that Master League shows afterwards: which scene is photographed, when, from where and with which lens. **Nothing in the match itself.**

**The strongest knobs:** `shotPattern[].percent` (how often a pattern is taken) and `shotPattern[].fovY` (lens).

## The calculation

```
for each scene (goal, save and so on) one of its patterns is drawn by percent                        1420B4F20
moment:  timing.point (the scene's beginning, the key moment, its end), offset and a random part of range      1420B92F0
camera:  cameraPos.point is the thing it stands by, offsetXZ and angleXZ around it, offsetY above;  lookAt the same     142177AE0
```

Inside `142177AE0` the boards of the stadium keep the camera from standing behind them.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `shotPattern[0..16].percent` | u32, percent | +0x56c+0x18i | +0x38+0x48i | live | `1420B4F20` | How often this pattern is taken for its scene. |
| `shotPattern[0..16].scene` | u32, number | +0x570+0x18i | +0x3c+0x48i | live | `1420B4F20` | For which scene. |
| `shotPattern[0..16].fovY` | f32, degrees | +0x564+0x18i | +0x20+0x48i | live | `142177AE0` | Lens. |
| `shotPattern[0..16].timing.interval` | u32, steps | +0x50+0x50i | +0x40+0x48i | live | `1420B92F0` | When. |
| `shotPattern[0..16].timing.offset` | u32, steps | +0x54+0x50i | +0x44+0x48i | live | `1420B92F0` | as the row above |
| `shotPattern[0..16].timing.point` | u32, steps | +0x58+0x50i | +0x48+0x48i | live | `1420B92F0` | as the row above |
| `shotPattern[0..16].timing.range` | u32, steps | +0x5c+0x50i | +0x4c+0x48i | live | `1420B92F0` | as the row above |
| `shotPattern[0..16].cameraPos.angleXZ` | f32, m, degrees | +0x10+0x50i | +0x8+0x48i | live | `142177AE0` | Where the camera stands. |
| `shotPattern[0..16].cameraPos.isLocalTransform` | bool, m, degrees | +0x14+0x50i | +0xc+0x48i | live | `142177AE0` | as the row above |
| `shotPattern[0..16].cameraPos.offsetPoint` | u32, m, degrees | +0x18+0x50i | +0x10+0x48i | live | `142177AE0` | as the row above |
| `shotPattern[0..16].cameraPos.offsetXZ` | f32, m, degrees | +0x1c+0x50i | +0x14+0x48i | live | `142177AE0` | as the row above |
| `shotPattern[0..16].cameraPos.offsetY` | f32, m, degrees | +0x20+0x50i | +0x18+0x48i | live | `142177AE0` | as the row above |
| `shotPattern[0..16].cameraPos.point` | u32, m, degrees | +0x24+0x50i | +0x1c+0x48i | live | `142177AE0` | as the row above |
| `shotPattern[0..16].lookAt.angleXZ` | f32, m, degrees | +0x30+0x50i | +0x24+0x48i | live | `142177AE0` | Where it looks. |
| `shotPattern[0..16].lookAt.isLocalTransform` | bool, m, degrees | +0x34+0x50i | +0x28+0x48i | live | `142177AE0` | as the row above |
| `shotPattern[0..16].lookAt.isOffsetFromGround` | bool, m, degrees | +0x35+0x50i | +0x29+0x48i | live | `142177AE0` | as the row above |
| `shotPattern[0..16].lookAt.offsetXZ` | f32, m, degrees | +0x38+0x50i | +0x2c+0x48i | live | `142177AE0` | as the row above |
| `shotPattern[0..16].lookAt.offsetY` | f32, m, degrees | +0x3c+0x50i | +0x30+0x48i | live | `142177AE0` | as the row above |
| `shotPattern[0..16].lookAt.point` | u32, m, degrees | +0x40+0x50i | +0x34+0x48i | live | `142177AE0` | as the row above |
