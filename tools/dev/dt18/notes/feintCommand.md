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

@fields
list[].data[].angleBase | live | degrees | Direction of the stick against the man.
list[].data[].angleL | live | degrees | Tolerance to one side.
list[].data[].angleR | live | degrees | Tolerance to the other.
list[].data[].count | live | times | How often.
list[].data[].downRate | live | share | How far the stick must be pushed.
list[].data[].sec | live | s | Time allowed.
list[].enable | live | switch | Whether the entry counts.
list[].mirror | live | switch | Both sides.
* | dead | | No reader found.
@end
