# The small questions

Who has the ball, how fast a man goes, whose half he is in, what the coach has ordered: about thirty questions of a line or two that the rules ask all the time.
`pes_adapter.cpp` has one function for each, named after what it answers, with its arguments above it.

Two names elsewhere in this code are wrong by it: `0x14043C430` is no km/h but **a hundred metres in so many seconds** (32.7 is about 11 km/h, 22.5 is 16, 17.7 is 20,
12.9 is 28), and `0x140587E70` measures to the goal a man's side **defends** (INF: by which list it reads).

**1:1 with PES's (01-01-27).** `pes_match_check`: 0 differ, every call of four whole matches compared (levels 5, 5, 2 and 0). What no match asks is asked by made-up cases
([tests/made_up/small.cpp](../../../tests/made_up/small.cpp)), 0 differ, and every line has run. Four whole matches with these functions (38,821, 45,727, 45,635 and 51,759 frames) are
the same as without any function of ours, in every byte of every frame but the time a frame took and the program's commit.
