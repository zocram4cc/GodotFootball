# studiumPositionData.o (constant_stadium.bin)

**What it governs.** The same as a stadium's own table, see [demoarea_st000](demoarea_st000.md): the standard one, for a stadium that has none (not proven from its name and place in the list). Which numbers the match settings can hold was not followed, so no reader is counted here.

**The strongest knobs:** as there.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `AudiencFixationPoint[0..1].x` | f32 | +0x30+0xci | +0x8+0xci | no reader found | - | No reader found that asks for this one by its own number. |
| `AudiencFixationPoint[0..1].y` | f32 | +0x34+0xci | +0xc+0xci | no reader found | - | as the row above |
| `AudiencFixationPoint[0..1].z` | f32 | +0x38+0xci | +0x10+0xci | no reader found | - | as the row above |
| `AwaySeatArea.BackLeft` | f32 | +0x50 | +0x20 | no reader found | - | as the row above |
| `AwaySeatArea.BackRight` | f32 | +0x54 | +0x24 | no reader found | - | as the row above |
| `AwaySeatArea.MainLeft` | f32 | +0x58 | +0x28 | no reader found | - | as the row above |
| `AwaySeatArea.MainRight` | f32 | +0x5c | +0x2c | no reader found | - | as the row above |
| `AwaySeatDirection.AwaySeatDirection` | f32 | +0x60 | +0x30 | no reader found | - | as the row above |
| `BehindTheGoal.BehindTheGoal` | f32 | +0x70 | +0x34 | no reader found | - | as the row above |
| `BoardPosition[0..7].x` | f32 | +0x80+0xci | +0x38+0xci | no reader found | - | as the row above |
| `BoardPosition[0..7].y` | f32 | +0x84+0xci | +0x3c+0xci | no reader found | - | as the row above |
| `BoardPosition[0..7].z` | f32 | +0x88+0xci | +0x40+0xci | no reader found | - | as the row above |
| `Entrance[0..1].isUse` | bool | +0xe0+0x10i | +0x98+0x10i | no reader found | - | as the row above |
| `Entrance[0..1].x` | f32 | +0xe4+0x10i | +0x9c+0x10i | no reader found | - | as the row above |
| `Entrance[0..1].y` | f32 | +0xe8+0x10i | +0xa0+0x10i | no reader found | - | as the row above |
| `Entrance[0..1].z` | f32 | +0xec+0x10i | +0xa4+0x10i | no reader found | - | as the row above |
| `MedicalArea[0..1].x` | f32 | +0x100+0xci | +0xb8+0xci | no reader found | - | as the row above |
| `MedicalArea[0..1].y` | f32 | +0x104+0xci | +0xbc+0xci | no reader found | - | as the row above |
| `MedicalArea[0..1].z` | f32 | +0x108+0xci | +0xc0+0xci | no reader found | - | as the row above |
| `ProhibitionArea[0..7].x` | f32 | +0x120+0xci | +0xd0+0xci | no reader found | - | as the row above |
| `ProhibitionArea[0..7].y` | f32 | +0x124+0xci | +0xd4+0xci | no reader found | - | as the row above |
| `ProhibitionArea[0..7].z` | f32 | +0x128+0xci | +0xd8+0xci | no reader found | - | as the row above |
| `ShiftArea.x` | f32 | +0x180 | +0x130 | no reader found | - | as the row above |
| `ShiftArea.y` | f32 | +0x184 | +0x134 | no reader found | - | as the row above |
| `ShiftArea.z` | f32 | +0x188 | +0x138 | no reader found | - | as the row above |
| `TechnicalArea[0..1].x` | f32 | +0x190+0xci | +0x13c+0xci | no reader found | - | as the row above |
| `TechnicalArea[0..1].y` | f32 | +0x194+0xci | +0x140+0xci | no reader found | - | as the row above |
| `TechnicalArea[0..1].z` | f32 | +0x198+0xci | +0x144+0xci | no reader found | - | as the row above |
