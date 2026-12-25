# Periods, clock and final whistle

What the match's clock shows, how much time is added on, when the referee ends a half, and what comes after it: the break, extra time, a shoot-out or
the end. PES's own rules, written by hand.

| file | holds |
|---|---|
| `numbers.hpp` | **every number, with its meaning.** The one place to change how much is added on, or how long the referee waits |
| `clock.hpp`, `clock.cpp` | the clock's speed, the time added on, "the time is up" |
| `final_whistle.hpp`, `final_whistle.cpp` | is this the moment to end the half? |
| `periods.hpp`, `periods.cpp` | what follows a half: level or not, away goals, extra time, shoot-out |
| `pes_adapter.cpp` | where PES asks, and what is read of its match |

## The clock

A half has 45 minutes, a half of extra time 15. With a match length of M minutes each frame of play is worth 100/M units of 1/60 second. While play is
stopped the clock goes on slowly (half a unit a frame), and the same is added on at the end.

## The time added on

Every stoppage adds something once, at the moment everybody is put to his place. It is not the time it took:

| stoppage | first half, extra time | second half |
|---|---|---|
| throw-in | 1 | 1.75 |
| goal kick, corner, free kick | 3 | 5.25 |
| penalty | 4 | 7 |
| goal | 5 | 8.75 |
| a substitution, for **every frame** it takes | 3 | 5.25 |

One stands for 18 frames of play, a third of a second. In a match of ten minutes that is 3 seconds of the match, so a goal in the second half adds 26. It ends at
**six minutes**, and only whole minutes count.

## The final whistle

From then on the referee waits for a quiet moment. He ends the half, whatever the score,

- at the latest a minute (of real time) after the time was up;
- when the side with the ball has not been in the last third for 4 seconds in all;
- when it plays the ball out of its own box or over the line of its own third;
- when the ball is lost to an opponent in midfield, or a long clearance is in the air that both sides run for;
- at every goal kick; at a throw-in farther than 8 m from the box;
- when a throw-in near the box takes more than 5 seconds, or a corner more than 10;
- when 30 seconds pass in which nothing comes of it.

He never ends it while the ball is in the last third, in front of the goal, while a foul waits for its whistle, or while the taker of a set piece turns to the ball.

## What follows

| after | comes |
|---|---|
| first half | half-time |
| second half | the end; if the two sides are level, extra time or a shoot-out, if the match has them |
| extra time | the end; if it brought as many goals to both, a shoot-out, if the match has one |

"Level" counts the first of two matches, and away goals if they decide.

## Proof

Only the question for the final whistle can be compared by `pes_match_check`; for the others see
[pes-port-CleanMatchFlow](../../../docs/ports/pes-port-CleanMatchFlow.md). 0 of 94,500 random situations and of the real calls beside them differ, and every
line here ran. A whole match with extra time and a shoot-out (25,027 frames) and a stretch with a goal (2,839) are the same byte for byte with PES's functions and with these. In the match nobody
scored; what follows a half that is not level was compared on random scores only.

Evidence: [pes-re-A6Writers](../../../docs/re/pes-re-A6Writers.md).
