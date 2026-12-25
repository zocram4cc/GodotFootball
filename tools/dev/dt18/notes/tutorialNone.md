# tutorialNone.o (constant_tutorial.bin)

**What it governs.** The training exercises: where men, cones and panels stand, how many points give bronze, silver and gold, when an exercise is failed. **Nothing in a match.** This page stands for all 28 tables of `constant_tutorial.bin` and `constant_tutorialConsole.bin`, one for each exercise, all with the same fields.

**The strongest knobs:** `gradeBronze`, `gradeSilver`, `gradeGold`, and `limitiTime`.

**Trap.** `intValue01` to `10` and `floatValue01` to `10` mean something else in each exercise.

## Who reads it

The exercise that runs asks for its table by a number (`140A42F40`) and keeps the pointer; `1404C9D10` (grades, time, `intValue...`) and `142175020` (kind of panel) are the readers found. The others are surely read through the kept pointer; as they concern no match, that was not followed.

## Fields

@fields
grade* | live | points | Points for the medal.
intValue* | live | | Depends on the exercise.
limitiTime | live | s | Time allowed.
panelType | live | number | Kind of the target panels.
* | open | | Not followed, see above.
@end
