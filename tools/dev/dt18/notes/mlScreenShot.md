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

@fields
shotPattern[].percent | live | percent | How often this pattern is taken for its scene.
shotPattern[].scene | live | number | For which scene.
shotPattern[].fovY | live | degrees | Lens.
shotPattern[].timing.* | live | steps | When.
shotPattern[].cameraPos.* | live | m, degrees | Where the camera stands.
shotPattern[].lookAt.* | live | m, degrees | Where it looks.
@end
