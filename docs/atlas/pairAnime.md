# pairAnime.o (constant_team.bin)

**What it governs.** Not known. The names would point to: the shoulder to shoulder of two men. That is no evidence. **What is left of it is the shielding**: when a man with the ball puts his body between it and an opponent by himself.

**The strongest knobs**

1. `protectAuto1` to `protectAuto5`: the five situations in which he shields without a button.
2. `protectDribbleTouchNum`: for how many touches of a dribble he may do so.

**Traps**

- All of `decideTiming...`, `moveContact...`, `stopContact...`, `stamina...`, `highballEnable` have no reader: 27 of 34 values. When a duel is decided, and who wins it, is in [contact](contact.md) and in the exe (docs/re/pes-re-contact.md).
- In the installed file that we looked at, all 17 changed values are among these.

## The calculation

`14077A240`, `140779770`, for a man and the opponent next to him, ball in play, both upright:

```
only if the ball is within 22 m of the shielding man (exe), and no cut of the last 0.4 s
protectAuto1:  the opponent is nearer than 4 (exe) and in front
protectAuto2:  he dribbles or traps, the ball is quick, and the opponent comes from the side the ball goes to (within 20 degrees)
protectAuto3:  he dribbles or traps, and the opponent comes from another side
protectAuto4:  the ball belongs to nobody, and he is within 19 of it
protectAuto5:  the ball rolls slowly past him at 10 to 45 km/h, and he is nearer to it than the opponent
protectButton: a human shields only while he holds the button. Off at stock
```

In words: switched off, men let themselves be pushed off the ball more easily, but turn and pass sooner. The units of the exe's 4, 19 and 22 are not certain; metres squared fits (not proven).

## For the patch

17 values are changed (`decideTiming.moveSec` 0, `stamina.effect` 0.86 and others), for earlier decisions and heavier legs. By all we know none of it reaches the match.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `protectAuto1` | bool, switch | +0xd | +0x55 | live | `14077A240` | See above. |
| `protectAuto2` | bool, switch | +0xe | +0x56 | live | `14077A240` | as the row above |
| `protectAuto3` | bool, switch | +0xf | +0x57 | live | `14077A240` | as the row above |
| `protectAuto4` | bool, switch | +0x10 | +0x58 | live | `14077A240` | as the row above |
| `protectAuto5` | bool, switch | +0x11 | +0x59 | live | `140779770` | as the row above |
| `protectButton` | bool, switch | +0x12 | +0x5a | live | `1407788E0`, `14077A240` | See above. |
| `protectDribbleTouchNum` | u32, touches | +0x14 | +0x5c | live | `140776E10`, `140779DF0`, `14077B140` | 0 switches the shielding out of a dribble off. Higher: longer. |
| `decideTiming.moveSec` | f32 | +0x40 | +0x8 | no reader found | - | No reader found. |
| `decideTiming.pes15TestDecideTiming.enable` | bool | +0x30 | +0xc | no reader found | - | as the row above |
| `decideTiming.pes15TestDecideTiming.maxSec` | f32 | +0x34 | +0x10 | no reader found | - | as the row above |
| `decideTiming.pes15TestDecideTiming.minSec` | f32 | +0x38 | +0x14 | no reader found | - | as the row above |
| `decideTiming.stopSec` | f32 | +0x48 | +0x18 | no reader found | - | as the row above |
| `highballEnable` | bool | +0x4 | +0x1c | no reader found | - | as the row above |
| `moveContact.firstAttackEnd.enable` | bool | +0x50 | +0x20 | no reader found | - | as the row above |
| `moveContact.firstAttackEnd.paraDiff` | u32 | +0x54 | +0x24 | no reader found | - | as the row above |
| `moveContact.pes15TestMoveContact.calcType` | u32 | +0x90 | +0x28 | no reader found | - | as the row above |
| `moveContact.pes15TestMoveContact.defenceIdealRot.margin` | f32 | +0x60 | +0x2c | no reader found | - | as the row above |
| `moveContact.pes15TestMoveContact.defenceIdealRot.max` | f32 | +0x64 | +0x30 | no reader found | - | as the row above |
| `moveContact.pes15TestMoveContact.defenceIdealRot.min` | f32 | +0x68 | +0x34 | no reader found | - | as the row above |
| `moveContact.pes15TestMoveContact.defenceIdealRot.paraDown` | f32 | +0x6c | +0x38 | no reader found | - | as the row above |
| `moveContact.pes15TestMoveContact.dropOut.enable` | bool | +0x70 | +0x3c | no reader found | - | as the row above |
| `moveContact.pes15TestMoveContact.dropOut.minSec` | f32 | +0x74 | +0x40 | no reader found | - | as the row above |
| `moveContact.pes15TestMoveContact.enable` | bool | +0x9c | +0x44 | no reader found | - | as the row above |
| `moveContact.pes15TestMoveContact.neutralEnd` | bool | +0x9d | +0x45 | no reader found | - | as the row above |
| `moveContact.pes15TestMoveContact.speedDiff.paraDown` | f32 | +0x80 | +0x48 | no reader found | - | as the row above |
| `moveContact.pes15TestMoveContact.speedDiff.value` | f32 | +0x84 | +0x4c | no reader found | - | as the row above |
| `moveContact.pes15TestMoveContact.tackleResultSetAnime` | bool | +0xa4 | +0x50 | no reader found | - | as the row above |
| `moveEnable` | bool | +0xc | +0x54 | no reader found | - | as the row above |
| `stamina.effect` | f32 | +0xc0 | +0x60 | no reader found | - | as the row above |
| `stamina.max` | f32 | +0xc4 | +0x64 | no reader found | - | as the row above |
| `stamina.min` | f32 | +0xc8 | +0x68 | no reader found | - | as the row above |
| `stopContact.keepBodyAngleSub` | f32 | +0xd0 | +0x6c | no reader found | - | as the row above |
| `stopContact.myGoalAngleEnable` | bool | +0xd4 | +0x70 | no reader found | - | as the row above |
| `stopEnable` | bool | +0x20 | +0x74 | no reader found | - | as the row above |
