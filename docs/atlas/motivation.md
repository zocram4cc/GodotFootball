# motivation.o (constant_player.bin)

**What it governs.** Not known. The names would point to: what good or bad motivation does to a man's abilities: two factors. That is no evidence. **We found no code that asks for this object**: not by number, not by name, and in the memory of a running match nobody but the table of all objects holds it.

**The strongest knobs:** none.

**What decides instead:** the form arrow, which acts on the abilities in the exe before the match.

## For the patch

`effect_up` is 2.5 and `effect_down` 2 (stock 1.05 and 0.95). By their names both would raise abilities, even bad motivation, to twice and more. By all we know they are not read, so nothing of it happens.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `param_rate.effect_down` | f32 | +0x10 | +0x8 | no reader found | - | No reader found. |
| `param_rate.effect_up` | f32 | +0x14 | +0xc | no reader found | - | as the row above |
