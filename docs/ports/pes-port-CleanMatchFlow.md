# The match as a sequence, by hand (CleanMatchFlow)

What was rewritten in readable C++, how it is compared with PES, and what is left. The rules themselves are in the modules' READMEs.

| module | holds | PES functions replaced |
|---|---|---|
| [match_steps](../../src/pes/match_steps/README.md) | the names of all steps, the list for each stoppage, the runner | `0x14044C880` `0x140451FD0` `0x140452260` `0x1404524E0` `0x1404526A0` `0x1404505D0` `0x1404537B0` `0x140453890` `0x140453530` |
| [match_periods](../../src/pes/match_periods/README.md) | clock, time added on, final whistle, what follows a half | `0x14050B9B0` `0x14044CE80` `0x1404494E0` `0x1404491D0` |
| [computer_coach](../../src/pes/computer_coach/README.md) | the computer's style, its changes, captain and takers after a change | `0x14051E910` `0x140521090` `0x140521930` `0x14051F5F0` |
| [set_pieces](../../src/pes/set_pieces/README.md) | who takes a set piece, the wall | `0x1404A7D60` `0x1404A9CE0` `0x140A621F0` |

They share `src/pes/match_controller.hpp` (PES's match controller and match record, as named fields) and `src/pes/role.hpp`.

## How a function that gives orders is compared

`pes_match_check` runs PES's function and ours on the same state. A step of the match starts films, sends messages and writes the next list: run twice it
would change the match. So the comparison was made with an addition to `pes_check.cpp` that is not in the repository:

1. Every function that acts on the rest of the program (message, fade, film, the online session's table, the steps' own functions) is caught at link time
   (`--wrap`) while both sides run. It is only written down, with its arguments and the bytes they point to, and answers from a script.
2. PES's side runs, then the memory is put back, then ours. The two lists of orders, all declared memory, the registers and the answer have to be the same.
3. After every real call the same is done on random situations: the fields the function reads get random values, and are put back afterwards.
4. PES calls some of these a few times a match only. They are looked at besides, at every 150th run of the step list.

Compared this way: stretches after a goal, before a kick-off, in play and before a goal, 0 differences in all of them. Played with and without the
modules, the frames are the same byte for byte: a whole match with extra time and a shoot-out (25,027 frames, 0:0), 19,187 frames up to the end of another
shoot-out (3:3), 2,839 frames with a goal, 4,681 before a kick-off.

Things that cost time:

- Read all arguments out of the registers **before** the first call into PES: every call overwrites them. Real calls may still look right.
- PES's sorts are not all stable, and one leaves a trace in memory: call PES's own (`0x140A79640`).
- The clock is the sum of a hidden number and `+0x0C`; to set a minute take the hidden part off first.

## What is left

The functions of the single steps are still PES's. `RunStep` in `match_steps/pes_adapter.cpp` shows which function belongs to which step. By use in a match:

| step | function | what is known |
|---|---|---|
| `kAwaitKick` | `0x14044D2E0` | every frame of a dead ball: the judge looks once more, a player may choose another taker or a second man (commands 0x1B, 0x1D, 0x1E), a throw-in that lost its thrower starts anew |
| scenes 0x03 to 0x0B | `0x140446390` and nine functions under it | each has three phases: start the film, wait for it (`0x14044E460` says how long), put away |
| fades | `0x1404488E0`, `0x1404489D0`, `0x140448C90` | 0.5 s, slowly 1 s; a cut and a wipe 0.1 s |
| `kPlacePlayers`, `kSettlePlayers` | `0x14044A2A0`, `0x14044BB40` | the first waits for PES's placement (match `+0x11B0` reaches 0x14), the second 20 frames more, and forgets the kept card |
| `kShowCaption` | `0x14044BFB0` | the name of who comes on |
| `kChooseTakers` | `0x140447B50` | asks for the players' files again where they are missing, then `set_pieces` |
| `kQuickThrowIn` | `0x14044B8A0`, `0x140450AC0`, `0x140444F00`, `0x14044E230` | the ball no higher than 1.5 m, slower than 45 km/h, within 20 m of where it went out |
| `kAwaitQuickFreeKick` | `0x14044DDA0`, `0x1404507D0`, `0x140444D20` | outside the penalty areas, the ball slower than 30 km/h, and in two seconds still within 7 m of the spot |
| `kCarryOutSubstitutions` | `0x140449D20` | |
| `kOfferGamePlan`, `kAwaitCoaches` | `0x140448E50`, `0x14044A3E0` | |

Where the other players stand at a set piece has not been begun: it starts at `0x140A3C890` and match `+0x11B0`
([pes-re-setpiece-choreography](../re/pes-re-setpiece-choreography.md)).

Next: `0x140444D20` and `0x140444F00`. They are questions without orders, so `PES_REPLACE_ANSWERS` compares them in any match.
