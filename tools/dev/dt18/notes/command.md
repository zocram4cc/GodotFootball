# command.o (constant_match.bin)

**What it governs.** Small rules of the pad: what happens to a button that is let go. **All its switches are off in the stock game.**

**The strongest knobs:** none in the stock state.

**Trap.** `kickAngleChangeOffer...` have no reader. Whether the direction of a kick can still be changed after the button is not set here.

## The calculation

```
kickCommandCreateButtonPull on:   a kick is ordered when the button is let go, not while it is held          1408AC500
burstR1PullDelete.enable on:      a burst is taken back when the sprint button is let go,
                                  .dribble: also while dribbling,  .trap: also while the ball is still coming    1409323D0
```

## For the patch

Nothing is changed here.

## Fields

@fields
burstR1PullDelete.dribble | gated | switch | See above.
burstR1PullDelete.enable | live | switch | See above.
burstR1PullDelete.trap | gated | switch | See above.
kickCommandCreateButtonPull | live | switch | See above.
* | dead | | No reader found.
@end
