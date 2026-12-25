# modeMatchup.o (constant_match.bin)

**What it governs.** One small mode of play with few men and repeated starts (number 8 of the modes, not proven to be the one against one training). **Nothing in a normal match.**

**The strongest knobs:** none for a match.

## The calculation

```
start of each round: the ball at restartPosTable[n],  the men around it by playerPosTable[m]: distance and direction to the ball and to the opponent
n = restartPosNo,  m = playerPosNo;   a value outside the table: one after the other                               14050C490, 1409F5840
gk_entry on: with keepers                                                                                          14044D110
```

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `gk_entry` | u32, switch | +0x0 | +0x8 | live | `14044D110` | Keepers take part. |
| `playerPosNo` | u32, number | +0x4 | +0xc | live | `1409F5840` | Which row, or in turn. |
| `playerPosTable[0..8].enemyAngle` | f32, m, degrees | +0x20+0x10i | +0x10+0x10i | live | `1409F5840` | Where the men start. |
| `playerPosTable[0..8].enemyDist` | f32, m, degrees | +0x24+0x10i | +0x14+0x10i | live | `1409F5840` | as the row above |
| `playerPosTable[0..8].kickerAngle` | f32, m, degrees | +0x28+0x10i | +0x18+0x10i | live | `1409F5840` | as the row above |
| `playerPosTable[0..8].kickerDist` | f32, m, degrees | +0x2c+0x10i | +0x1c+0x10i | live | `1409F5840` | as the row above |
| `restartPosNo` | u32, number | +0xc | +0xa0 | live | `14050C490` | Which row, or in turn. |
| `restartPosTable[0..5].x` | f32, m | +0xb0+0x8i | +0xa4+0x8i | live | `14050C490` | Where the ball starts. |
| `restartPosTable[0..5].z` | f32, m | +0xb4+0x8i | +0xa8+0x8i | live | `14050C490` | as the row above |
