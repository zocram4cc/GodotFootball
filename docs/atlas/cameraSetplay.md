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

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `fk.ballChase.isEnabled` | bool, switch | +0x10 | +0x8 | live | `14087B750` | See above. |
| `fk.ballChase.lookDelay` | f32, share | +0x14 | +0xc | live | `14087B750` | See above. |
| `fk.ballChase.posDelay` | f32, share | +0x18 | +0x10 | live | `14087B750` | See above. |
| `fk.cameraChangeType` | u32, 0 to 2 | +0x24 | +0x14 | live | `14087A170` | See above. |
| `fk.fixedChangeTime` | f32, s | +0x28 | +0x18 | live | `14087A170` | See above. |
| `fk.keepTime` | f32, s | +0x2c | +0x1c | live | `14087A170` | See above. |
| `fk.lineOutChangeTime` | f32, s | +0x30 | +0x20 | live | `14087A170` | See above. |
| `pk.keepTime` | f32, s | +0x40 | +0x24 | live | `14087A170` | See above. |
| `pk.lineOutChangeTime` | f32, s | +0x44 | +0x28 | live | `14087A170` | See above. |
