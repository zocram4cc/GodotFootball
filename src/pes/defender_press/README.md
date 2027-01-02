# Who goes to the man on the ball

The defending team sends one man to face him, and sometimes a second one to help. PES's own rules, written by hand in place of three translated functions and
the ones only they call.

| file | holds |
|---|---|
| `numbers.hpp` | **every number, with its meaning.** The one place to change it |
| `press.hpp`, `press.cpp` | the rules that are sums. No address of PES's in them |
| `pes_adapter.cpp` | where PES asks, the order of the questions, and what they read of its match |

**The first man.** The one of ours who goes for the ball marks the carrier, if he is within 8 m of him (10 m if he did so before) and stands between him and
our goal, or has the ball in reach. Otherwise the [marking](../marking/README.md) of all men finds somebody. Who marks the carrier gets the order to face him.

**The second man.** Asked every frame, in this order. One second man at most, and none while the goalkeeper holds the ball or the ball is above 1.5 m.

| situation | who comes |
|---|---|
| one of ours is within 3 m of the carrier (5 m if he shoots) and not in the back line | he |
| Gegenpressing is ordered | the nearest from the line in front of the first man's |
| the carrier is where our Containment Area wants him, with one of ours at his inner side or his back | the nearest of midfield and attack, 100 degrees round from the first man |
| a forward pass has just come, at most 2 s ago | the nearest who may leave his man |
| otherwise, if help is wanted (table below) | the nearest from the line in front of the first man's, 50 degrees round from him |

He must be within 6 m of the carrier (`near_enough`), and **behind him, seen from our goal**: the first man stands in front, the second comes from the back.

| help is wanted, and he may come from farther | |
|---|---|
| Defensive Style Frontline Pressure and the ball in their half; the ball within 10 m of our box; just after losing the ball (4 s) | wanted |
| Tight Marking on the carrier | wanted |
| the team defends at its most aggressive, or has team level 6 | wanted, 10 to 12 m |
| Gegenpressing, or it is late and we are behind for more than 5 s | wanted, 22 m, from any side |

He leaves his own man only if that man is no danger: not near our last line, not up to 20 m from it unless another one takes over. He goes on for 2 s, then only
while the first man is within 5 m of him.

## Odd, and kept

- PES keeps two copies of the team here. Who faces the carrier is read from the one the match has, everything else from the one being worked on.
- After the ball is lost, "press at once" is switched on by the first man looked at and then holds for all after him; the first one is judged without it in part.
- A branch for goal kicks exists in PES, but its condition never comes true; it is left out.

## Asked of other modules

The marking of the other men (`1405325E0`, `140530320`, `14052F720`, `140532F70`, [marking](../marking/README.md)) and the pressing of a team steered by hand
(`140531E00`, [defender_search](../defender_search/README.md)).

## Proof

`pes_match_check` ([developing](../../../docs/developing.md)) with a development harness (not in the repository) that puts random situations into a running match's
memory: 0 of 51,423 calls differ for the first man, 0 of 143,289 for who faces him and 0 of 143,289 for the second man, and every line here ran.

A whole match, 39,270 frames, is the same with PES's functions and with ours (defender_press, defender_tackle, keeper_rush and keeper_save together),
byte by byte.

Evidence: [pes-re-defensive-shape](../../../docs/re/pes-re-defensive-shape.md) 5, [pes-re-press-coord](../../../docs/re/pes-re-press-coord.md),
[pes-re-press-eval](../../../docs/re/pes-re-press-eval.md).
