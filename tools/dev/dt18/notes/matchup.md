# matchup.o (constant_player.bin)

**What it governs.** By its names how close and at which angle a defender goes at the carrier. **We found no code that asks for this object**: not by number, not by name, and in the memory of a running match nobody but the table of all objects holds it.

**The strongest knobs:** none.

**What decides instead:** [tackle](tackle.md), [defenceCover](defenceCover.md) and the exe (docs/re/pes-re-press-eval.md).

## For the patch

11 of 12 values are changed, for defenders who go in from farther away and from the side. By all we know none of it reaches the match.

## Fields

@fields
* | dead | | No reader found.
@end
