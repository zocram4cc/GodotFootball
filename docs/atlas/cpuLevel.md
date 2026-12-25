# cpuLevel.o (constant_match.bin)

**What it governs.** Not known. The names would point to: what the computer may do at each difficulty level. That is no evidence. **We found no code that asks for this object**: not by number, not by name, and in the memory of a running match nobody but the table of all objects holds it.

**The strongest knobs:** none.

**What decides instead:** a table in the exe, asked through `140A604D0` with the level and a row number: whether it makes chance runs, counter runs, concepts and so on. docs/re/pes-re-tactics.md and pes-re-carrier-ai.md name the rows found.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `Info[0..33].lerp` | bool | +0x10+0x20i | +0x8+0x20i | no reader found | - | No reader found. |
| `Info[0..33].lv1` | f32 | +0x14+0x20i | +0xc+0x20i | no reader found | - | as the row above |
| `Info[0..33].lv2` | f32 | +0x18+0x20i | +0x10+0x20i | no reader found | - | as the row above |
| `Info[0..33].lv3` | f32 | +0x1c+0x20i | +0x14+0x20i | no reader found | - | as the row above |
| `Info[0..33].lv4` | f32 | +0x20+0x20i | +0x18+0x20i | no reader found | - | as the row above |
| `Info[0..33].lv5` | f32 | +0x24+0x20i | +0x1c+0x20i | no reader found | - | as the row above |
| `Info[0..33].lv6` | f32 | +0x28+0x20i | +0x20+0x20i | no reader found | - | as the row above |
| `Info[0..33].lv7` | f32 | +0x2c+0x20i | +0x24+0x20i | no reader found | - | as the row above |
