# ballplayerDebug.o (constant_player.bin)

**What it governs.** Not known. The names would point to: a switchboard of Konami's: abilities, playing styles, skills and computer styles forced on every man for a test. That is no evidence. **We found no code that asks for this object**: not by number, not by name, and in the memory of a running match nobody but the table of all objects holds it.

**The strongest knobs:** none.

**What decides instead:** the players' own data.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `cpustyle[0..6]` | u32 | +0x10+0x4i | +0x8+0x4i | no reader found | - | No reader found. |
| `param[0..56]` | u32 | +0x30+0x4i | +0x24+0x4i | no reader found | - | as the row above |
| `playstyle[0..17]` | u32 | +0x120+0x4i | +0x108+0x4i | no reader found | - | as the row above |
| `skill[0..27]` | u32 | +0x170+0x4i | +0x150+0x4i | no reader found | - | as the row above |
