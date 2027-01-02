# What the goalkeeper does with the ball that comes to him

Catch, punch, push away, block, clear or leave it. PES's own rules, written by hand in place of a translated function and three parts of it.

| file | holds |
|---|---|
| `numbers.hpp` | **every number, with its meaning.** The one place to change it |
| `save.hpp`, `save.cpp` | the sums for his hands. No address of PES's in them |
| `pes_adapter.cpp` | where PES asks, and the order in which he tries things |

**He does the first thing in the list that he can do.** The choice draws no number; PES's motions now and then do. Whether he *can* is asked of PES's motions: is there one that reaches the ball so.

**Nobody has the ball** (a shot, a cross, a rebound). Its speed where he meets it and his ability to catch decide how he uses his hands:

| ability to catch | he catches below | he punches below | faster: he pushes it away |
|---|---|---|---|
| 40 | 64 km/h, from 20 m 72 | 92 | |
| 80 | 68 km/h, from 20 m 84 | 104 | |
| 99 | 70 km/h, from 20 m 90 | 110 | |

- A ball straight at him, below 0.9 of his height: 10 percent more if he faces it, 20 percent if it was played from more than 30 m.
- For 0.25 to 0.5 s after the kick (99 to 0 in catching) he only pushes the ball away, whatever its speed. An opponent's kick only.
- If he runs one way and the ball is on the other, he only pushes it.
- What he wanted does not reach the ball: snap under it, then punch, then push away or scoop it out.
- An opponent can get at a ball he could hold: he punches it, or clears it near the edge of the box.

**An opponent has the ball:** go into the tackle, catch, scoop a ball lower than 0.5 m, punch a higher one; if the ball lies free clear it, then block.

**The ball is outside his box:** clear, and otherwise block.

**Last of all,** when nothing reaches the ball: tackle, block, a late block, see it off.

## Odd, and kept

- One question he asks a second time with the first answer thrown away: only so that his memory is up to date.

## Asked of other modules

Every single "can he": catch, punch and scoop (`140582E10`, [meet_ball](../meet_ball/README.md)), snap (`14058EC10`, [past_line_ball](../past_line_ball/README.md)), clear
(`140585020`, [save_reach](../save_reach/README.md)), block (`14058F600`, [save_long](../save_long/README.md)). The late block (`140588CA0`) is still PES's.

## Proof

`pes_match_check` ([developing](../../../docs/developing.md)) with a development harness (not in the repository) that puts random situations into a running match's
memory: 0 of 73,326 calls differ, and every line here ran. In two thirds of them the answers of the "can he" functions were made up too, the same for PES's function and ours, and what each of them was
asked was compared as well.

A whole match, 39,270 frames, is the same with PES's functions and with ours (defender_press, defender_tackle, keeper_rush and keeper_save together),
byte by byte.

In a whole match the first call differs in twelve bytes of `0x1436F3314` and `0x14350B358`: PES builds a table there on its first use, which whoever reads it next does as well.
A call in which the goalkeeper may pick the ball up differs too: PES's function `1406B4580` takes a lock and fills a work buffer, neither of them the
keeper's own. Ours calls the same function and left the same bytes in all 100 places (five calls, 30-12-26).

Evidence: [pes-re-goalkeeper](../../../docs/re/pes-re-goalkeeper.md), sections 11 and 12.
