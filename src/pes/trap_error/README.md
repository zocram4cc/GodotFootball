# The error of a first touch

A man wants the ball to leave his first touch in a certain way. This module says what becomes of it: it goes off to one side, springs up, runs too far.

| file | holds |
|---|---|
| `numbers.hpp` | **every number, with its meaning.** The one place to change how clean a first touch is |
| `error.hpp`, `error.cpp` | the rules. No address of PES's in them |
| `pes_adapter.cpp` | where PES asks, and what the rules read of PES's match |

## What decides

**His control**, 0 to 1: Ball Control 40 is 0 and 99 is 1, as the mean of the ability in the data and the ability of the moment. With the weaker foot he counts as
a poorer man. Within half a second of the last touch of the ball he has 0.3 less, but for the error to one side.

| step | what happens |
|---|---|
| to one side | up to 5 degrees, 10 for a ball in the air; up to 15 and 25 when it comes much faster than he can handle: 15 km/h without control, 35 with the best |
| springs off | he can brake a ball by 55 km/h at the best. Less without control, less for a ball that overtakes him, less the faster he runs. What is too much lifts the ball, by up to 15 km/h; of a ball on the ground only three tenths count |
| too far | up to 2 km/h and a tenth of his speed, times what he lacks in control |
| keeps its pace | a ball that comes from behind and that he only slows keeps up to 0.8 of the pace he wanted to take off it, less the better his control |
| lifting it | without the Sombrero skill it errs more and may fail, in height and in length each three times in ten without control |

The errors come from his own [dice](../dice/README.md), as means of two or six draws: small ones are common, large ones rare.

## Proof

`pes_match_check` ([developing](../../../docs/developing.md)) in two stretches, and a development harness (not in the repository) that changes what PES's
function reads and compares the whole memory of the match: 53,991 changed states, 0 differ, every line ran. 9,000 frames of two stretches are the same
with PES's function and with this one, byte for byte.

Not known: what the byte +0x0C of the plan of a trap says (it makes large errors to the side as likely as small ones), and what PES's motion 3438 is.
