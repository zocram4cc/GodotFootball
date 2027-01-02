# What the man facing the carrier does

The first man of a defence has the order to face the man on the ball ([defender_press](../defender_press/README.md) gives it). What he then does is decided
anew every frame he thinks: he **stands off** (PES's DELAY) or **goes at him** (PRESS). PES's own rules, written by hand in place of `0x1406295A0`.

| file | holds |
|---|---|
| `numbers.hpp` | **every number, with its meaning** |
| `match_up.cpp` | the rules, in the order PES asks them: the first that answers wins |
| `pes_adapter.cpp` | PES's call and the answer |

## The rules, first to last

1. Out of open play he goes to his place; only a goal kick is followed, and the kick's pass is gone after. A tutorial can order every man about.
2. A low team level never presses. An order already waiting for him (delay or press) is taken.
3. A team-mate about to touch the ball holds him, and so does his side having a man who goes for the ball.
4. The carrier caught is gone at: within 3 m of the ball while the carrier has more than 0.4 s of a touch's motion left, or with the carrier down, hurt or
   beaten.
5. A team at its most aggressive: in the first 25 minutes of a half (15 of the second) the five first of the list go.
6. Clearly nearer the ball than the carrier: he goes (by 1 m; by 5 m with nobody on the ball). Then, a team-mate already pressing near the ball: he
   stands off.
7. The team's settings: Gegenpress goes; all out attack sends the first three, goes for a ball ahead of the man just after it changed, and sends a man out of
   the back line for a ball nobody has; with the game late and behind, or tight marking of the carrier, a man out of the back line goes; at the top team level
   (or marking him with nobody on the ball) a ball well up the pitch is gone at; a person's team waits for the man the person steers. A ball held 2 s within
   3 m is gone at.
8. A press just begun is kept. A man running fast whose point lies far off his heading stands off.
9. **The goalkeeper with the ball is gone at, and a man shooting within 3 m.**
10. He goes if he gets to the ball clearly before the carrier once the carrier's touch is done, or if the ball has run 1.5 m from the carrier and he is at
    most 3 m farther from it.
11. Ball-side but well off the line from the ball to our goal, he first gets back onto it.
12. **Otherwise he goes only if covered**: a team-mate with an order to cover, delay, cut the pass or (some) mark stands near the ball on our goal's side of it,
    or stands off himself. If nobody is, he stands off.

## Odd, and kept

- PES asks two switches of its own (`0x140CA1A50`, 12 and 13) that are written as always on; the branches they would take are left out.
- PES works out the angle between the two men's courses, the line the team covers up to and a few more values and uses none of them.
- "Early in the second half" compares the match's minute with 60, so it means its first 15 minutes.
- For the third setting of Pressing (not in the game's menu, INF) only the ball's place decides.

## Asked of other modules

Who the carrier is (`0x14062AC40`, [their_man](../their_man/README.md)), three motion classes (`0x140A6E050`, `0x140A6E1C0`, `0x140A6E3F0`) and the tactics and instructions
readers ([order_traits](../order_traits/README.md)), the match clock (`0x140A74DB0`, [match_minute](../match_minute/README.md)), and the caller `0x14092A340` ([think](../think/README.md)).

## Proof

Evidence: [pes-re-defensive-shape](../../../docs/re/pes-re-defensive-shape.md) 17.

`pes_match_check` runs PES's own function and this one on the same state and compares the answer, the registers and the dice (it writes nothing).

- Two matches, 0 differ: teams 711 against 701, seed 5, 9000 frames (1598 calls); 701 against 702, seed 3, 20000 frames (6324 calls).
- Made-up situations put into the same matches (ball, men, their motions and orders, the team's settings, the frame's analysis, pads, a tutorial): 21280 and
  25280 calls, 0 differ. With them every line of the module ran (gcov: `match_up.cpp` 197 of 197, `match_up.hpp` 3 of 3, `pes_adapter.cpp` 4 of 4;
  `numbers.hpp` holds no code) and every branch went both ways. The situations are made by a harness in the check build that is not kept in the repository.
