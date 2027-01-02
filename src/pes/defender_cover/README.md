# Who covers the man at the carrier, and where

One defender goes at the man on the ball ([defender_press](../defender_press/README.md)); behind him the team puts up to two more, the other two corners of a
triangle. PES's own rules, written by hand in place of `0x1406315B0` with `0x140632210` and the other functions only it calls, asked every fourth frame.

| file | holds |
|---|---|
| `numbers.hpp` | **every number, with its meaning.** `Settings` is what a patch can change: `constant_team.bin`, `defenceCover.o` |
| `when.cpp` | is there cover, for whose line, and does the first man stand well |
| `places.cpp` | where the two stand |
| `men.cpp` | who takes the places, and the wait before a changed man is told |
| `pes_adapter.cpp` | the pass itself: the man covered, and the orders |

**The man covered** is the one with the order to face the carrier, or else the one who goes for the ball.

**When.** The ball is in our own half, or no farther upfield than a line set by the attack level and (7 s after a kick-off and later) the coach's Defensive
Line (once covering, a metre less); and the man covered is within 25 m of the ball. A man ordered to stay up for the counter never covers.

**Where.** The places are measured from the deeper of the ball and the man covered, both 0.8 s ahead; within 20 m of our goal it is the ball itself. Each
stands to one side of the line straight back (turned toward the goal near our box), some metres away (`coverDist`, more far from our goal and against a high
ball).

- Is the first man between ball and goal, as he will be in a moment? Then the two stand wide (`coverDfAngle` to `coverAngle`). If he is beaten they close up
  behind him (`coverDfAngle2`).
- With the ball wide the inner man stands wider still, and behind the end man of a line he turns toward the touchline (`baseAngleCutSide0`, `...1`).
- A carrier running across at 11 to 16 km/h pulls both the way he goes (`adjustZ`).
- A place is left empty when the point it is measured from is more than 55 degrees round, seen from our goal, on that place's side; when the first man is the
  end of his line (the outer place); or when his own place in the formation already holds it.
- Before the order goes out the place is corrected: it keeps the width of a man already inside it, a back-line man gives ground back toward his line and by our
  goal line keeps the middle, and with the ball well ahead the place slides toward the man's own width.

**Who.** The man whose place in the formation is nearest the point (no farther than `checkDistBaseToCover`), counting against him: running is for free,
standing costs 15 m; a back-line man does not leave the box's width; where the cover can wait for the pass, only the line covered is asked. A place still
empty is looked over again by where the men are now: that search never takes a forward or turns round a man on his way home, and `isNearPlayerAssign` lets it
take a man whose formation place is on the other side. A man already marking finishes his mark first.

**A change is slow in a team that does not fit.** A newly chosen man gets the order only after `maxWaitTime` turns, less the better he plays with the man he
covers, none at a fit of 50; meanwhile nobody covers from that place.

## Odd, and kept

- The man a team leaves up front is held back by where the ball is, ten metres times the direction of attack: for one of the two teams that looks behind him.
  The same test in the second search takes the ball's place in the world, not in the team's frame.
- At attack level -1 (all behind) the line of cover gets nothing added, though 0 takes 40 m off.
- PES reads a byte in its record of the places that nothing ever sets; a second test of a narrow man compares a number with itself. Both are left out.

## Asked of other modules

The counting of the lines (`14063FA70`, [line_count](../line_count/README.md)), who is on the ball's side of his line (`1406405C0`, [defender_reach](../defender_reach/README.md)), the receiver's room
(`140697560`, [defender_search](../defender_search/README.md)), the lane test (`140A53DF0`, [asked_more](../asked_more/README.md)), and the order's writers and its priority (`140A40000`, `140A42940`,
[side_orders](../side_orders/README.md)). The callers above `140535C60` are still PES's.

## Proof

Evidence: [pes-re-defensive-shape](../../../docs/re/pes-re-defensive-shape.md) 4, 15 and 16; the settings in [the atlas](../../../docs/atlas/defenceCover.md).

`pes_match_check` runs PES's own code and these functions on the same state and compares answer, registers, every written byte and the dice.

- Two matches, 0 differ: `0x1406315B0` 540 and 2228 calls, `0x14062ACF0` 60221 and 177079, `0x140630150` 10 and 287.
- Made-up situations put into a running match (ball, lines, men, orders, settings, the pass's memory) reach what no match reaches: 40500 and 41700 calls of
  `0x1406315B0` in the two matches, 0 differ. With them every line of the module ran in a comparison (gcov: `when.cpp` 98 of 98, `places.cpp` 305 of 305,
  `men.cpp` 235 of 235, `pes_adapter.cpp` 95 of 95, `cover.hpp` 14 of 14; `numbers.hpp` holds no code). The situations are made by a harness in the check
  build that is not kept in the repository.
- The two matches: teams 711 against 701, seed 5, 9000 frames; 701 against 702, seed 3, 20000 frames. Between them they ask `0x1406315B0` 2768 times.
