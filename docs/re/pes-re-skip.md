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

## Why the films run on (seen 29-12-26)

A probe of every condition showed one that refused every film after the walk-in: the player is deaf (`+0x4E`). `0x141F60890` (a match's
film) sets it for every scene but the ceremonies (`0x70001` to `0x7001B`, and `0x7001F` on), `0x141F621A0` (a result's) always, and so
does the common set-up `0x141F5C9F0` when the context's `+0x522F` is set. INF: PES presses such a film from outside; the code that does
was not found, so the order leaves a deaf film alone.

The goal's replay does not use its film's button. `0x1420B4180` reads button 8 itself, after PES's permission check, and its callers end
the replay on a yes.

## Skip and Replay Control

- Skip is PES's button 8: the films' poll `0x141F57440` and the replay's `0x1420B41BA` and `0x1420B4229`. Another replay class also
  takes button 17 (`0x1420B9DE0`).
- INF: Replay Control is button 19. The goal replay reads it at `0x1420B79E3` into `+0x669`, and the replay's vtable slot 1
  (`0x1420B6980`) hands it out. Who asks, and which state follows, was not traced.
- Which pad button 8 and 19 are was not established. PES's own prompt shows A for Replay Control, so the order `skip` should stay off A:
  Start on the pad, Space or Escape on the keyboard. Replay Control, when built: A, and the key C (no coach key uses it).

## Open

- The goal's replay: while `skip` is pending, set button 8 in the pad that `0x1420B4180` reads (`0x141B524C0`, the pad manager at
  `0x1437F0A58`), for that frame alone. Whether a pad stands there in `pes_match` was not seen.
- The films that are deaf: who presses them in PES.
- Tried and taken out, not proven: pressing deaf films, and answering `0x1420B4180` by hand. The one build with both, with main's layer
  built from source, played the ten-minute match without any `skip` to 217:129 where it had been 0:7. Which of them did it is not known.
