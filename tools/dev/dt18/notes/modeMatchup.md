# modeMatchup.o (constant_match.bin)

**What it governs.** One small mode of play with few men and repeated starts (number 8 of the modes, not proven to be the one against one training). **Nothing in a normal match.**

**The strongest knobs:** none for a match.

## The calculation

```
start of each round: the ball at restartPosTable[n],  the men around it by playerPosTable[m]: distance and direction to the ball and to the opponent
n = restartPosNo,  m = playerPosNo;   a value outside the table: one after the other                               14050C490, 1409F5840
gk_entry on: with keepers                                                                                          14044D110
```

## Fields

@fields
gk_entry | live | switch | Keepers take part.
playerPosNo | live | number | Which row, or in turn.
playerPosTable[].* | live | m, degrees | Where the men start.
restartPosNo | live | number | Which row, or in turn.
restartPosTable[].* | live | m | Where the ball starts.
@end
