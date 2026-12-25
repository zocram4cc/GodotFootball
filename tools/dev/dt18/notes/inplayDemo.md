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

@fields
BlendTime | live | s | See above.
addPenaltyX | live | m | See above.
addPenaltyZ | live | m | See above.
connectLimit | live | steps | Higher: gestures begin more easily.
isHard | live | switch | See above. Off at stock.
onoff | live | switch | See above.
targetAngleType | dead | | No reader found.
@end
