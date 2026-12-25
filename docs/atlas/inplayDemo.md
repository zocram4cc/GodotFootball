# inplayDemo.o (constant_match.bin)

**What it governs.** The short gestures of men during play: a hand raised, a curse after a chance. Only whether and when such a motion may begin.

**The strongest knob:** `onoff`: without it there are none.

**Trap.** `addPenaltyX` and `Z` are metres around the penalty area, no penalties.

## The calculation

```
a gesture may begin within connectLimit steps after a place in the running motion that allows it        1407E6F80, 1407E7260, 1407EB9E0
stronger gesture near the opponents' box: from addPenaltyX m before it, addPenaltyZ m beside it;  isHard: everywhere
it is blended in over BlendTime s
```

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `BlendTime` | f32, s | +0x0 | +0x8 | live | `1407E7260` | See above. |
| `addPenaltyX` | f32, m | +0x4 | +0xc | live | `1407E7260` | See above. |
| `addPenaltyZ` | f32, m | +0x8 | +0x10 | live | `1407E7260` | See above. |
| `connectLimit` | f32, steps | +0xc | +0x14 | live | `1407E6F80`, `1407E7260`, `1407EB9E0` | Higher: gestures begin more easily. |
| `isHard` | bool, switch | +0x10 | +0x18 | live | `1407E7260` | See above. Off at stock. |
| `onoff` | bool, switch | +0x11 | +0x19 | live | `1407EB520` | See above. |
| `targetAngleType` | u32 | +0x14 | +0x1c | no reader found | - | No reader found. |
