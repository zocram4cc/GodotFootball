# The computer's coach

How much a side of the computer's risks, and whom its coach changes: when, and for whom. PES's own rules, written by hand.

| file | holds |
|---|---|
| `numbers.hpp` | **every number, with its meaning.** The one place to change when a coach attacks, or how tired a man may get |
| `style.hpp`, `style.cpp` | attack, balance or defence |
| `substitutions.hpp`, `substitutions.cpp` | who is tired, who comes on, which change helps the score |
| `pes_coach.hpp` | a side's changes in PES's memory, and the coach who hears what happens in the match |
| `pes_adapter.cpp` | where PES asks |

## How much he risks

He thinks about it whenever play is stopped and the kick is awaited, and he looks at the score, the clock and the strength of both teams, at nothing else: not at
the ball, not at tired men, not at red cards.

- **At the kick-off he draws.** The clearly stronger side attacks 8 times in 10, the weaker one 5, two even sides 4. He keeps to that until a minute between the 10th and
  the 45th (sometimes to half-time), then he goes over to balance. Behind, a defender gives it up earlier; ahead, an attacker does.
- **In the second half** he goes to attack as soon as he is behind, and to defence as soon as he is ahead. From balance only two goals move him.
- **From a minute between the 73rd and the 82nd** only the result counts: ahead he defends, level or behind he attacks. So it is in extra time.
- Two kinds of coach are as they are: one never defends, one never attacks.
- The first of two matches, the second, and the last one of a group have their own rules; away goals count where the competition has them.

## Whom he changes

He thinks of it at half-time, before extra time, and every second minute of the second half: one coach in the even minutes, the other in the odd ones.

1. **Somebody hurt** goes off at once.
2. **Tired men.** How many of his changes he uses, and from which minute, depends on the team's setting (late, usual, early): two thirds from minute 70; a third
   from minute 60 and two thirds from 70; two thirds from 55 and all from 65. A forward goes off at 25, 40 or 45 % stamina, a full-back or midfielder at 20,
   30 or 40 %. Forwards go first. The centre-backs and the goalkeeper never go off for that.
   A man in good form is left on until he has half of that. **Whoever has scored as many goals as anybody of his side, or prepared half of them, stays on.**
3. **A better man for the score**, if he is not ahead: one such change, a second from minute 60, a third from 70. A reserve comes on for a man from central
   midfield forward who has not scored, if his overall in that position is higher than what the other is worth: a man on the pitch counts ten more, and
   stamina takes up to a fifth off. A Super-sub counts six more, and is kept for the second half.

Who comes on is the reserve nearest to the line that is needed, then the one who can play the position, then the stronger one.
After a goal the scorer is taken off the list, and a side that is now ahead forgets the changes it wanted for the score.

`INF` marks what is inferred, not proven.

## Proof

0 of 120,160 random situations and of the real calls beside them differ, and every line here ran; how the function that hears the match is compared, says
[pes-port-CleanMatchFlow](../../../docs/ports/pes-port-CleanMatchFlow.md). A whole match with extra time and a shoot-out (25,027 frames) and a stretch with a goal (2,839) are the same byte for
byte with PES's functions and with these.

Evidence: [pes-re-match-management](../../../docs/re/pes-re-match-management.md).
