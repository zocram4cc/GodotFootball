# feintCommand.o (constant_match.bin)

**What it governs.** Which movements of the sticks make which feint for a human player. A list of 35 entries, each a chain of stick positions.

**The strongest knobs**

1. `list[].data[].sec`: how much time there is for each part of the movement.
2. `list[].data[].angleL`, `angleR`: how exact the direction must be.
3. `list[].enable`: whether the feint can be made at all.

**Traps**

- For the computer it means nothing: it chooses feints directly ([feint](feint.md)).
- The table also holds words (name of the feint, of the stick and of the kind of movement), which `tools/dt18_atlas.py` does not print; nor does it print the values of this object.
- `feintLV` and `feintMode` have no reader.

## The calculation

`1408A9E80`, once at the start: for each entry that is on, the name is looked up among 44 feints of the exe, and each part of the movement is stored as

```
stick within  angleBase - angleL .. angleBase + angleR   degrees against the way he faces,  pushed to at least downRate,  count times,  within sec seconds
mirror on:  the same to the other side is added
```

In words: wider angles and longer times make feints easier, and more often by mistake.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `list[0..34].data[0..5].angleBase` | f32, degrees | ? | +0x930+0x2b0i+0x60j | live | `1408A9E80` | Direction of the stick against the man. |
| `list[0..34].data[0..5].angleL` | f32, degrees | ? | +0x934+0x2b0i+0x60j | live | `1408A9E80` | Tolerance to one side. |
| `list[0..34].data[0..5].angleR` | f32, degrees | ? | +0x938+0x2b0i+0x60j | live | `1408A9E80` | Tolerance to the other. |
| `list[0..34].data[0..5].count` | u32, times | ? | +0x960+0x2b0i+0x60j | live | `1408A9E80` | How often. |
| `list[0..34].data[0..5].downRate` | f32, share | ? | +0x964+0x2b0i+0x60j | live | `1408A9E80` | How far the stick must be pushed. |
| `list[0..34].data[0..5].sec` | f32, s | ? | +0x988+0x2b0i+0x60j | live | `1408A9E80` | Time allowed. |
| `list[0..34].enable` | bool, switch | ? | +0xb70+0x2b0i | live | `1408A9E80` | Whether the entry counts. |
| `list[0..34].mirror` | bool, switch | ? | +0xbb8+0x2b0i | live | `1408A9E80` | Both sides. |
| `feintLV` | u32 | +0x14 | +0x908 | no reader found | - | No reader found. |
| `feintMode` | u32 | +0x18 | +0x90c | no reader found | - | as the row above |
