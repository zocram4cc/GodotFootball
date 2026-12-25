# Small readers of a match's frames

Each reads what `pes_match` writes from its input and prints a few lines. Build one with `g++ -std=c++20 -O2 -Isrc tools/dev/match_frames/NAME.cpp -o NAME`
from the same commit as `pes_match`: another build's frames are refused or read wrongly.

- `course.cpp`: periods and goals, with their frames.
- `cards.cpp`: goals, periods, men sent off, men on the pitch, and long spells in which the ball lies still (a hang).
- `men_and_contact.cpp` (`v` lists each case): men whose hips leave their place, against how near the next man is.
- `pose_jumps.cpp`: a pose that jumps from one frame to the next, against the movement before and after.
