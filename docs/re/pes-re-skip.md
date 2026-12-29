# PES's skip button in the match

PES has no pause over a film. Pressing its button during one ends the film, where PES allows it. The order `skip` does the same
(`apps/pes_match_flow.cpp`, `SkipScene`).

The reading is from the image. Headless matches show that so far only the walk-in ends on the order: see "What the runs showed".

## How PES reads the button

Every film in a match is a fox `FixDemo` player: the classes `FixDemoMode`, `Manager`, `Match`, `Result`, `Entrance` and `Replay`
share the slots below. No central code decides which film may be skipped. While a player plays (its step `+0x1D8` is 6), it polls for
itself (slot 13, `0x141F57440`; its step function calls it at `0x141F597D4`), and the answer is no when:

1. its byte `+0x4E` is set;
2. slot 20, `0x141F59DC0(player, 1)`, says the film may not be skipped now. It allows the film outright when `+0x50` is set or
   `0x141F159F0` gives nothing. Otherwise it goes by `+0x51`, by the match context's `+0x522C` with the player's `+0x1EC` and `+0x1F0`,
   and by `0x141F15A50`;
3. the film is a goal's (its first scene number is `0x30001` to `0x301B5`) and the player's holder (`+0x1B0`, object by
   `0x14041B640`) has its byte `+0x88` clear;
4. none of seven pads has button 8 down.

A yes calls slot 9 (`0x141F18CC0`, a jump to `0x15B591D60`), which sets `+0x54` and `+0x56`. At that step the player ends its film
(`+0x55`) if it may be skipped at all (`+0x4B`) and everything is loaded (`+0x21C` has the bits `0x1F`).

A film may be skipped by default: loading it writes 1 to `+0x4B` (`0x141F55450`). The walk-in is the one case found where the match's
owner writes it (`0x141FD07F4`, called from `0x141FD0320` with 0 on two paths and 1 on the third).

The order runs conditions 1 to 3 as PES's own code and, in place of condition 4, sets the two bytes of slot 9.

## The films

The last column names the numbered conditions above that can refuse the press. Which of them does, for a given film, has not been
observed.

| film | where its player hangs | is it skipped |
|---|---|---|
| walk-in | owner `+0x18F38` | yes, from the owner's state `0x0E` step 7 on, where the owner's `+0x4B` says so; seen to work before this change |
| goal celebration | director `0x1436F3F88` `+0x1E0` | unless 1, 2 or 3 |
| goal replay and replays in play | the replay (owner `+0x138`) `+0x350` | unless 1 or 2 |
| cards, fouls, substitutions | director `+0x1E0` | unless 1 or 2 |
| half time, full time | director `+0x1E0` | unless 1 or 2 |
| the end's ceremony | owner `+0x18F40` | unless 1 or 2 |
| films of a shoot-out | director `+0x1E0` | unless 1 or 2 |
| play, set pieces, the kicks of a shoot-out | no film | no: the order does nothing |

A walk-in's `skip` waits until its player polls, because the match may still be loading when the order comes. Any other `skip` counts
for the films that poll at that frame and is then dropped, as a button's press is.

The highlights shown at a break have orders of their own, next and end, which this change does not touch.

## What the runs showed

Two matches of 711 against 701 at stadium 29 (a draw with extra time and a shoot-out; ten minutes with seven goals), each played with no
`skip`, with one `skip` into each kind of film, and with one before every frame:

- Without `skip` both matches are equal to main's in every frame.
- With `skip` both run to their end with the same score.
- The walk-in is cut from 6,773 frames to 104.
- No other film ends sooner: goals, half time, full time and the shoot-out's films take as many frames as without the order. The table
  above says what PES's code allows, not what the order does yet.

## Open

- Which condition refuses the films after the walk-in: the permission check, the goal flag, `+0x4B` or a load bit of `+0x21C` (set by
  `0x141F571D0`). Logging each of them for every player that polls would show it.
- Whether a replay ends with its film when the button is pressed, or also needs the replay's own order (`0x141FDB520`).
- When `+0x88` of a goal film's holder is set.
