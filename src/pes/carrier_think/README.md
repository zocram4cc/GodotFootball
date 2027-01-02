# The man at the ball: one think

What the computer's man with the ball does each time he thinks, in PES's order. `think.hpp` is the think (PES's function `0x142110D30`),
`plan_step.hpp` the step of it that makes his plan (`0x14211D710`); `pes_adapter.cpp` puts both in PES's place.

## The think

1. If a kick of his has just touched the ball, the moment is noted.
2. A brain that is switched off does nothing and keeps its last command.
3. **He looks around:** which parts of the think are due this frame, what he sees of every man ([carrier_passes](../carrier_passes/README.md)),
   how far the attack is, his plan step (below) and what he sees of each pass.
4. If he is in the middle of a kick, he goes through with it; nothing else is thought of.
5. Otherwise he forgets his last choice and, unless a human steers him, keeps a carry ready, so that there is always something to do: a dribble,
   and his side's goalkeeper a choice of his own in its place (number 19; what it makes him do is not read).
6. For 0.1 s after his own kick he thinks of nothing new.
7. When due, he puts his thoughts in order by his plan ([carrier_list](../carrier_list/README.md)), thinks them through, and takes the first
   one no rule forbids ([carrier_choice](../carrier_choice/README.md)).
8. The choice becomes his command.

## The plan step

Before he thinks of a pass or a shot he makes a plan for where the move goes, and asks whether the way there is open.

1. A man a human steers makes no plan.
2. His plans are prepared, one is chosen ([carrier_plan](../carrier_plan/README.md)), and the chosen one says where the next step goes.
3. **Is the way there open?** He looks in a cone of 60 degrees from where he stands towards that place, a third of the distance long but at least
   6 m and at most 15 m. The way is open when there is at most one opponent in the cone, at most one presses him, his motion is not one of a man
   being jostled, and it is not the case that he has the shot-from-the-middle plan while already in front of goal and in range.

## Proof

`pes_match_check`, 0 differ in two matches (711v701 seed 5 and 701v702 seed 3: the think 159,554 and 128,477 calls, the plan step 17,832 and
13,972); every line ran, the plan step's human and shot-from-the-middle cases in made-up situations. Whole matches with them are the translated
ones in every byte of every frame but the clock of the frame and the build's commit (35,772 and 62,397 frames, 31-12-26).

Its calls of translated functions run at PES's stack depth (`CallFromPesFrame`): with them 32 bytes deeper, a later function of PES's read
other leftovers on the stack and one float of the brain came out different ([how players decide](../../../docs/how-players-decide.md), Open).

## Open

- The last value PES gives its cone (1) has no known meaning.
- What the goalkeeper's own carry (choice 19) makes him do.
His view, how pressed he is, the round of his thoughts, whether he may wait and where his plan heads: `../carrier_rounds`.

`plain_command_adapter.cpp`: 0x14210F090 by hand. UNPROVEN: not built, not compared.
