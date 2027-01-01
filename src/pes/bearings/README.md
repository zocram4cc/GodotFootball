# Angles, distances and steps

The sums with directions that nearly every rule of PES asks for, in one place. Bearings run from 0 to 360 degrees from the line across the pitch towards +x. PES has
its own arc tangent and a table of 513 sines, so a bearing can be a little off the exact one; the code here makes the same small errors.

**1:1 with PES's (01-01-27).** `pes_match_check`: 0 differ, every call of four whole matches compared (levels 5, 5, 2 and 0). What no match asks is asked by made-up cases
([tests/made_up/small.cpp](../../../tests/made_up/small.cpp)), 0 differ, and every line has run. Four whole matches with these functions (38,821, 45,727, 45,635 and 51,759 frames) are
the same as without any function of ours, in every byte of every frame but the time a frame took and the program's commit.
