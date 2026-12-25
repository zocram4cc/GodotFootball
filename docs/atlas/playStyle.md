# playStyle.o (constant_player.bin)

**What it governs.** Not known. The names would point to: a table of playing styles against situations. That is no evidence. **We found no code that asks for this object**: not by number, not by name, and in the memory of a running match nobody but the table of all objects holds it.

**The strongest knobs:** none.

**What decides instead:** the styles' own numbers in the exe, docs/re/pes-re-playing-styles.md.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `style[0..21].kind[0..20].style` | u32 | +0x10+0x60i+0x4j | +0x8+0x54i+0x4j | no reader found | - | No reader found. |
