# demoarea_st000.o (constant_stadium.bin)

**What it governs.** The free space around the pitch of one stadium: how far away the boards stand, where the men come on, where the coaches, the stretcher and the photographers may be. **This page stands for all 83 tables of single stadiums of the file.**

**The strongest knob:** `BoardPosition[]`: how much room there is for the run-up at a throw-in or a corner, and how far a man may run off the pitch.

**Traps**

- The game takes the table by the number of the stadium in the match settings, never by name. All tables have the same fields.
- The 4cc patch does not touch this file.
- `BoardPosition[].y` and `Entrance[].isUse` have no reader.

## Who reads it

| what | read by | for |
|---|---|---|
| `BoardPosition[].x`, `.z` | `1407331A0`, `140793D40`, `140943E90` | how far back a thrower or a corner taker can go |
| | `1407E3050`, `1407E4F50`, `1407ED3A0`, `1409EF270`, `140A0BCB0` | a man running off the pitch stops, slows or turns before the boards |
| | `140476010`, `1404771F0`, `1404B77D0`, `142177AE0` | places of men and cameras in scenes |
| `Entrance[]`, `ShiftArea` | `1405AE990`, `140476C50` | the walk-on |
| `MedicalArea[]` | `1409270F0` | where an injured man is taken |
| `TechnicalArea[]`, `ProhibitionArea[]`, `AudiencFixationPoint[]` | `14143BDB0` | where the people around the pitch stand and look |
| `AwaySeat...`, `BehindTheGoal` | `1404B9730`, `1404B6400` | which part of the stands belongs to the visitors, for scenes with the crowd |

The functions were identified by what they compare with what (not proven from the code around the reads, not worked out line by line).

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `BoardPosition[0..7].y` | f32 | +0x84+0xci | +0x3c+0xci | no reader found | - | No reader found. |
| `Entrance[0..1].isUse` | bool | +0xe0+0x10i | +0x98+0x10i | no reader found | - | No reader found. |
| `BoardPosition[0..7].x` | f32, m | +0x80+0xci | +0x38+0xci | live | `140476010`, `1404771F0`, `1407331A0`, `1407E3050`, `1407E4F50`, `1407ED3A0` and 3 more | Four boards: the farthest place a man may use. Higher: more room. |
| `BoardPosition[0..7].z` | f32, m | +0x88+0xci | +0x40+0xci | live | `140476010`, `1404771F0`, `1404B77D0`, `1407331A0`, `140793D40`, `1407E3050` and 6 more | as the row above |
| `AudiencFixationPoint[0..1].x` | f32, m | +0x30+0xci | +0x8+0xci | live | `14143BDB0` | See the table. |
| `AudiencFixationPoint[0..1].y` | f32, m | +0x34+0xci | +0xc+0xci | live | `14143BDB0` | as the row above |
| `AudiencFixationPoint[0..1].z` | f32, m | +0x38+0xci | +0x10+0xci | live | `14143BDB0` | as the row above |
| `AwaySeatArea.BackLeft` | f32, m | +0x50 | +0x20 | live | `1404B9730` | as the row above |
| `AwaySeatArea.BackRight` | f32, m | +0x54 | +0x24 | live | `1404B9730` | as the row above |
| `AwaySeatArea.MainLeft` | f32, m | +0x58 | +0x28 | live | `1404B9730` | as the row above |
| `AwaySeatArea.MainRight` | f32, m | +0x5c | +0x2c | live | `1404B9730` | as the row above |
| `AwaySeatDirection.AwaySeatDirection` | f32, m | +0x60 | +0x30 | live | `1404B9730` | as the row above |
| `BehindTheGoal.BehindTheGoal` | f32, m | +0x70 | +0x34 | live | `1404B6400` | as the row above |
| `Entrance[0..1].x` | f32, m | +0xe4+0x10i | +0x9c+0x10i | live | `1405AE990` | as the row above |
| `Entrance[0..1].y` | f32, m | +0xe8+0x10i | +0xa0+0x10i | live | `1405AE990` | as the row above |
| `Entrance[0..1].z` | f32, m | +0xec+0x10i | +0xa4+0x10i | live | `1405AE990` | as the row above |
| `MedicalArea[0..1].x` | f32, m | +0x100+0xci | +0xb8+0xci | live | `1409270F0` | as the row above |
| `MedicalArea[0..1].y` | f32, m | +0x104+0xci | +0xbc+0xci | live | `1409270F0` | as the row above |
| `MedicalArea[0..1].z` | f32, m | +0x108+0xci | +0xc0+0xci | live | `1409270F0` | as the row above |
| `ProhibitionArea[0..7].x` | f32, m | +0x120+0xci | +0xd0+0xci | live | `14143BDB0` | as the row above |
| `ProhibitionArea[0..7].y` | f32, m | +0x124+0xci | +0xd4+0xci | live | `14143BDB0` | as the row above |
| `ProhibitionArea[0..7].z` | f32, m | +0x128+0xci | +0xd8+0xci | live | `14143BDB0` | as the row above |
| `ShiftArea.x` | f32, m | +0x180 | +0x130 | live | `140476C50`, `1405AE990`, `14143BDB0` | as the row above |
| `ShiftArea.y` | f32, m | +0x184 | +0x134 | live | `140476C50`, `1405AE990`, `14143BDB0` | as the row above |
| `ShiftArea.z` | f32, m | +0x188 | +0x138 | live | `140476C50`, `1405AE990`, `14143BDB0` | as the row above |
| `TechnicalArea[0..1].x` | f32, m | +0x190+0xci | +0x13c+0xci | live | `14143BDB0` | as the row above |
| `TechnicalArea[0..1].y` | f32, m | +0x194+0xci | +0x140+0xci | live | `14143BDB0` | as the row above |
| `TechnicalArea[0..1].z` | f32, m | +0x198+0xci | +0x144+0xci | live | `14143BDB0` | as the row above |
