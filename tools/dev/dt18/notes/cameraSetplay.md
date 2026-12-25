# cameraSetplay.o (constant_match.bin)

**What it governs.** When the picture changes from the camera behind the taker back to the normal one, at free kicks and penalties.

**The strongest knobs**

1. `fk.cameraChangeType`: 0 never uses the free kick camera's own rules, 1 changes at a fixed time, 2 as the ball leaves.
2. `fk.ballChase.isEnabled`: the free kick camera follows the ball.

## The calculation

`14087A170`, `14087B750`:

```
free kick:   the camera stays for keepTime s after the kick;  type 1 and 2: at least until fixedChangeTime;  after a ball out of play lineOutChangeTime
penalty:     the same with pk.keepTime and pk.lineOutChangeTime
chase:       each step the camera's place goes posDelay, and the point it looks at lookDelay, of the way to the ball
```

In words: `posDelay` and `lookDelay` are shares per step, not times. Higher follows faster.

## Fields

@fields
fk.ballChase.isEnabled | live | switch | See above.
fk.ballChase.lookDelay | live | share | See above.
fk.ballChase.posDelay | live | share | See above.
fk.cameraChangeType | live | 0 to 2 | See above.
fk.fixedChangeTime | live | s | See above.
fk.keepTime | live | s | See above.
fk.lineOutChangeTime | live | s | See above.
pk.keepTime | live | s | See above.
pk.lineOutChangeTime | live | s | See above.
@end
