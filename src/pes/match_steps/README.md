# The steps of a match

Whenever the ball is not in play PES works through a list of steps: note the stop, show what happened, a replay, everybody to his place, wait for the kick.
Here are the names of all steps, the lists for every stoppage, and what runs them. PES's own rules, written by hand.

| file | holds |
|---|---|
| `steps.hpp` | the name of every step (PES's numbers 0 to 0x48) and the list that holds those to come |
| `stoppages.hpp`, `stoppages.cpp` | **which steps follow which stoppage.** The place to look first |
| `pes_adapter.cpp` | reads what the lists depend on out of PES's match, and hands each step to the function that carries it out |

`../match_controller.hpp` is PES's memory behind it, shared with [match_periods](../match_periods/README.md) and [computer_coach](../computer_coach/README.md).

## How it goes

1. While the ball is in play the only step is `kInPlay`. The judge says what happened (a goal, a foul, the ball is out, the half is over).
2. `StartStoppage` throws the list away and writes `kPlan`. That step writes the new list.
3. Every frame the list goes on as long as steps are done; one that is not holds it until the next frame.
4. The last step, `kAwaitKick`, ends when the ball is kicked: `StartPlay` writes `kInPlay` again.

Every list has three parts: what happened (`AddScene`: noted, then its scene), what else is worth a look (replays, a card kept back, a hurt man, a substitution),
and the restart (`AddPlacement`, `AddAwaitKick`).

| stoppage | what is special |
|---|---|
| goal | the replay, the substitution's scene, and a slow fade; a goal that decides the match ends it at once |
| foul | if the fouled side may go on quickly nothing else happens until it does or does not |
| offside | shown like a ball that went out |
| throw-in | near the line, with a man near the ball, there is no list at all: he takes it (`kQuickThrowIn`) |
| goal kick, corner | a replay only if there is one worth it |
| end of a half | the break, or the preparations for a shoot-out; at the end of the match its end |

A card kept back while the advantage was played is shown at the next stoppage, unless 16 minutes went by.

A few steps have no better name than their number: nobody has yet seen what they do. `INF` marks what is inferred, not proven.

## Proof

`pes_match_check` cannot compare a function that gives orders. How it was done instead:
[pes-port-CleanMatchFlow](../../../docs/ports/pes-port-CleanMatchFlow.md). 0 of 30,553 random situations and of the real calls beside them differ, in orders,
memory and answers, and every line here ran. A whole match with extra time and a shoot-out (25,027 frames) and a stretch with a goal (2,839) are the same byte for byte with PES's functions and
with these.

Evidence: [pes-re-A5Judge](../../../docs/re/pes-re-A5Judge.md) 3 and 4, [pes-re-foul-choreography](../../../docs/re/pes-re-foul-choreography.md) 4.
