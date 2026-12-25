# ballplayerSetplay.o (constant_player.bin)

**What it governs.** From where the computer shoots a free kick directly, and to whom it throws in.

**The strongest knobs**

1. `FreekickShoot.range_short`: nearer than this, everybody shoots.
2. `FreekickShoot.range_middle`: up to here the good takers shoot, and everybody from in front of the goal.
3. `FreekickShoot.range_max`: farther than this, nobody.

**Traps**

- `waitTimerMin` has no reader: the computer waits **3 s** before a free kick, from the exe.
- `FreekickShoot.range_width` and `Throwin.range_long` have no reader.
- `range_frontZ` is a half width: 12 means 24 m, 12 to each side of the middle.
- Kicks off to a side with "Indirect" from the referee are never shot.

## The calculation

### Free kick, `142136330`

`d` is the distance to the goal.

```
good taker  =  skill Long-Range Curler,  or Finishing >= 85,  or Curl >= 80
knuckler    =  skill Knuckle Shot, d > 30 m, in 4 of 10 cases

d < range_short                          shoots
range_short  <= d < range_middle         shoots if the ball lies in front of the goal (range_frontZ, range_max),  or good taker, or knuckler
range_middle <= d < range_max            shoots only as knuckler
else                                     passes or crosses
```

In words: Place Kicking plays no part in the choice, only in the kick. Raise `range_middle` for more shots by specialists from afar.

### Throw-in, `142135700`

```
a man is a target if he is from range_min to range_short m away, stands onside for the throw, and his place stays free  (3 to 8 m around him, more with the distance)
```

In words: the first who fits gets the ball. Higher `range_short`: longer throws of the computer.

## For the patch

Nothing is changed here.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `FreekickShoot.range_frontZ` | f32, m | +0x10 | +0x8 | live | `142136330` | Half width of the area in front of the goal. |
| `FreekickShoot.range_max` | f32, m | +0x14 | +0xc | live | `142136330` | Farthest direct shot; also the depth of that area. |
| `FreekickShoot.range_middle` | f32, m | +0x18 | +0x10 | live | `142136330` | Farthest direct shot but for knucklers. |
| `FreekickShoot.range_short` | f32, m | +0x1c | +0x14 | live | `142136330` | Up to here everybody shoots. |
| `FreekickShoot.range_width` | f32 | +0x20 | +0x18 | no reader found | - | No reader found. |
| `Throwin.range_long` | f32 | +0x30 | +0x1c | no reader found | - | No reader found. |
| `Throwin.range_min` | f32, m | +0x34 | +0x20 | live | `142135700` | Nearest target of a throw-in. |
| `Throwin.range_short` | f32, m | +0x38 | +0x24 | live | `142135700` | Farthest target of a throw-in. |
| `waitTimerMin` | f32 | +0x8 | +0x28 | no reader found | - | No reader found. The exe waits 3 s. |
