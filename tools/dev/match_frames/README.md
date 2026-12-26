# Small readers of a match's frames

Each reads what `pes_match` writes from its input and prints a few lines. Build one with `g++ -std=c++20 -O2 -Isrc tools/dev/match_frames/NAME.cpp -o NAME`
from the same commit as `pes_match`: another build's frames are refused or read wrongly.

- `course.cpp`: periods and goals, with their frames.
- `cards.cpp`: goals, periods, men sent off, men on the pitch, and long spells in which the ball lies still (a hang).
- `men_and_contact.cpp` (`v` lists each case): men whose hips leave their place, against how near the next man is.
- `pose_faults.cpp` (`-v` lists each case): men whose pose stands still while play goes on, is held for a frame, goes back and forth, jumps or blinks,
  whose legs stand while they run, or whose hips leave their place; counted apart for play, replays and scenes. It ends with the match, so
  `pes_match ... --one-match | pose_faults` stops by itself.
