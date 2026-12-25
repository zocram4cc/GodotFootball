# rating.o (constant_match.bin)

**What it governs.** The mark from 0 to 10 that a man gets at the end of the match. **Nothing in the match itself**, but form and value in career modes follow from it (inferred).

**The strongest knobs**

1. `addPoint.goal_or_assist`, `goal_over2`, `goal_over3`, `goal_over6`: what goals and assists add.
2. `addPoint.lost_goal_many`: what many goals against take away.
3. `baseRatingMin`, `baseRatingMax`: between which marks the rest moves.

**Traps**

- All `coef_...` lists have no reader found: how passes, duels and saves count comes from numbers in the exe (`140A2BDA0`, `140A2CA10` and their kin add points as things happen).
- `tools/dt18_atlas.py` does not print the values of this object yet.

## The calculation

`140A1D300`, once at the end:

```
mark = points gathered in the match, brought to baseRatingMin .. baseRatingMax
     + addPoint.goal_or_assist, ...over2, ...over3, ...over6  by the number of goals and assists,   goal_king for the most goals
     + addPoint.many_save for keepers,  - lost_goal_many,  - snatchedMany_dribble, - snatchedMany_pass  for losing the ball often
```

`angleDiffMoveAngleToPos` belongs to `140A23C10`, which sorts each man's movements.

## Fields

@fields
addPoint.assist_over4 | dead | | No reader found.
addPoint.* | live | points | See above.
angleDiffMoveAngleToPos | live | degrees | See above.
baseRatingMax | live | mark | See above.
baseRatingMedian | dead | | No reader found.
baseRatingMin | live | mark | See above.
distOneArrow | live | m | How far a man must be moved up or back on average for one arrow in the report after the match (inferred from the name; read in `140A23C10`).
distTwoArrow | live | m | The same for two arrows.
ratingMax | live | mark | Highest mark there is.
ratingMin | live | mark | Lowest.
subValue* | live | points | For a man who did not play the whole match: how far his mark is drawn to the middle, by the share he played (inferred from the names; read in `140A1D300`).
* | dead | | No reader found.
@end
