# rating.o (constant_match.bin)

**What it governs.** The mark from 0 to 10 that a man gets at the end of the match. **Nothing in the match itself**. What else uses the mark was not followed.

**The strongest knobs**

1. `addPoint.goal_or_assist`, `goal_over2`, `goal_over3`, `goal_over6`: what goals and assists add.
2. `addPoint.lost_goal_many`: what many goals against take away.
3. `baseRatingMin`, `baseRatingMax`: between which marks the rest moves.

**Traps**

- All `coef_...` lists have no reader found: how passes, duels and saves count comes from numbers in the exe (`140A2BDA0`, `140A2CA10` and their kin add points as things happen).

## The calculation

`140A1D300`, once at the end:

```
mark = points gathered in the match, brought to baseRatingMin .. baseRatingMax
     + addPoint.goal_or_assist, ...over2, ...over3, ...over6  by the number of goals and assists,   goal_king for the most goals
     + addPoint.many_save for keepers,  - lost_goal_many,  - snatchedMany_dribble, - snatchedMany_pass  for losing the ball often
```

`angleDiffMoveAngleToPos` belongs to `140A23C10`, which sorts each man's movements.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `addPoint.assist_over4` | f32 | +0x94 | +0xc | no reader found | - | No reader found. |
| `addPoint.assist_over2` | f32, points | +0x90 | +0x8 | live | `140A1D300` | See above. |
| `addPoint.goal_king` | f32, points | +0x98 | +0x10 | live | `140A1D300` | as the row above |
| `addPoint.goal_or_assist` | f32, points | +0x9c | +0x14 | live | `140A1D300` | as the row above |
| `addPoint.goal_over2` | f32, points | +0xa0 | +0x18 | live | `140A1D300` | as the row above |
| `addPoint.goal_over3` | f32, points | +0xa4 | +0x1c | live | `140A1D300` | as the row above |
| `addPoint.goal_over6` | f32, points | +0xa8 | +0x20 | live | `140A1D300` | as the row above |
| `addPoint.lost_goal_many` | f32, points | +0xac | +0x24 | live | `140A1D300` | as the row above |
| `addPoint.many_save` | f32, points | +0xb0 | +0x28 | live | `140A1D300` | as the row above |
| `addPoint.snatchedMany_dribble` | f32, points | +0xb4 | +0x2c | live | `140A1D300` | as the row above |
| `addPoint.snatchedMany_pass` | f32, points | +0xb8 | +0x30 | live | `140A1D300` | as the row above |
| `angleDiffMoveAngleToPos` | f32, degrees | +0x4 | +0x34 | live | `140A23C10` | See above. |
| `baseRatingMax` | f32, mark | +0x8 | +0x38 | live | `140A1D300` | See above. |
| `baseRatingMedian` | f32 | +0xc | +0x3c | no reader found | - | No reader found. |
| `baseRatingMin` | f32, mark | +0x10 | +0x40 | live | `140A1D300` | See above. |
| `distOneArrow` | f32, m | +0x40 | +0x1f8 | live | `140A23C10` | How far a man must be moved up or back on average for one arrow in the report after the match (not proven: only the name says so; read in `140A23C10`). |
| `distTwoArrow` | f32, m | +0x44 | +0x1fc | live | `140A23C10` | The same for two arrows. |
| `ratingMax` | f32, mark | +0x54 | +0x260 | live | `140A1D300` | Highest mark there is. |
| `ratingMin` | f32, mark | +0x58 | +0x264 | live | `140A1D300` | Lowest. |
| `subValue100percent` | f32, points | +0x5c | +0x268 | live | `140A1D300` | Taken off by the share of one of the man's counts in another, in ten steps (`140A1D300`). Which two counts was not worked out. |
| `subValue10percent` | f32, points | +0x60 | +0x26c | live | `140A1D300` | as the row above |
| `subValue20percent` | f32, points | +0x64 | +0x270 | live | `140A1D300` | as the row above |
| `subValue30percent` | f32, points | +0x68 | +0x274 | live | `140A1D300` | as the row above |
| `subValue40percent` | f32, points | +0x6c | +0x278 | live | `140A1D300` | as the row above |
| `subValue50percent` | f32, points | +0x70 | +0x27c | live | `140A1D300` | as the row above |
| `subValue60percent` | f32, points | +0x74 | +0x280 | live | `140A1D300` | as the row above |
| `subValue70percent` | f32, points | +0x78 | +0x284 | live | `140A1D300` | as the row above |
| `subValue80percent` | f32, points | +0x7c | +0x288 | live | `140A1D300` | as the row above |
| `subValue90percent` | f32, points | +0x80 | +0x28c | live | `140A1D300` | as the row above |
| `coef_df_1on1[0..9]` | f32 | +0xc0+0x4i | +0x44+0x4i | no reader found | - | No reader found. |
| `coef_df_base[0..9]` | f32 | +0xf0+0x4i | +0x6c+0x4i | no reader found | - | as the row above |
| `coef_df_other[0..9]` | f32 | +0x120+0x4i | +0x94+0x4i | no reader found | - | as the row above |
| `coef_df_snatch[0..9]` | f32 | +0x150+0x4i | +0xbc+0x4i | no reader found | - | as the row above |
| `coef_dribble[0..9]` | f32 | +0x180+0x4i | +0xe4+0x4i | no reader found | - | as the row above |
| `coef_gk[0..9]` | f32 | +0x1b0+0x4i | +0x10c+0x4i | no reader found | - | as the row above |
| `coef_pass[0..9]` | f32 | +0x1e0+0x4i | +0x134+0x4i | no reader found | - | as the row above |
| `coef_receive[0..9]` | f32 | +0x210+0x4i | +0x15c+0x4i | no reader found | - | as the row above |
| `coef_run[0..9]` | f32 | +0x240+0x4i | +0x184+0x4i | no reader found | - | as the row above |
| `coef_shoot[0..9]` | f32 | +0x270+0x4i | +0x1ac+0x4i | no reader found | - | as the row above |
