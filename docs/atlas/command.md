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

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `burstR1PullDelete.dribble` | bool, switch | +0x20 | +0x8 | read, no effect at stock | `1409323D0` | See above. |
| `burstR1PullDelete.enable` | bool, switch | +0x21 | +0x9 | live | `1409323D0` | See above. |
| `burstR1PullDelete.trap` | bool, switch | +0x22 | +0xa | read, no effect at stock | `1409323D0` | See above. |
| `kickCommandCreateButtonPull` | bool, switch | +0xc | +0x14 | live | `1408AC500` | See above. |
| `kickAngleChangeOfferNowAnimeKick` | u32 | +0x4 | +0xc | no reader found | - | No reader found. |
| `kickAngleChangeOfferTimer` | f32 | +0x8 | +0x10 | no reader found | - | as the row above |
| `shootKickAngleChangeOfferTimer` | f32 | +0x10 | +0x18 | no reader found | - | as the row above |
