# setplayGuideCommon.o (constant_match.bin)

**What it governs.** Two things about the goal kick, and which of the free kick tables is fetched.

**The strongest knobs**

1. `goalKickMode`: whether a goal kick follows the gauge directly.
2. `goalKickBackSpin`: the choice between two rules for its back spin.

**Traps**

- `goalKickBackSpin` looks like an amount and is a **switch**: anything above 0 is the same. The amount is in the exe.
- `thinkDistNear` and `thinkDistMiddle` choose between tables whose values are not used
  ([setplayGuideFreeKickNear](setplayGuideFreeKickNear.md)), so they change nothing either, unless the tables' `debugParameter` differ.

## The calculation

`140810840`, once per goal kick:

```
goalKickMode not 0 and a gauge was used:   the kick goes by the gauge, in the direction of the stick
else:                                      it goes to the point of goalKick.o, with a gauge worked out from the distance
```

In words: off, even a player's own goal kick is only aimed at a point and struck as hard as that point needs.

`14081CBE0`, once per kick, for its spin:

```
goalKickBackSpin > 0:   vertical spin = -4 * (0.9 - 0.1 * stick)
else, a goal kick like any lofted dead ball:   between -2 and -4 by the distance to the goal, 0.1 per metre, times the same bracket
```

In words: minus is back spin. Goal kicks are taken so far from the goal that the other rule reaches its limit of -4 too, so the switch changes little
unless the stick asks for top spin.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `freekickDebug` | bool | +0x0 | +0x8 | no reader found | - | No reader found. |
| `goalKickBackSpin` | f32, switch | +0x4 | +0xc | live | `14081CBE0` | Above 0: always the back spin of a goal kick. 0 or less: the rule of the other dead balls, which also allows top spin. |
| `goalKickMode` | u32, 0 or 1 | +0x8 | +0x10 | live | `140810840`, `140A502F0` | 0: gauge passed over, and the free kick's middle table is fetched. 1: gauge used. |
| `thinkDistFar` | f32 | +0xc | +0x14 | no reader found | - | No reader found. |
| `thinkDistMiddle` | f32, m | +0x10 | +0x18 | read, result unused | `140A502F0` | Only chooses the far table, whose values are not used. |
| `thinkDistNear` | f32, m | +0x14 | +0x1c | read, result unused | `140A502F0` | Only chooses the near table, whose values are not used. |
