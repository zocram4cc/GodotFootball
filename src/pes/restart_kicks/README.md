# What the man at a restart plays

Called by [carrier_restart_kick](../carrier_restart_kick/README.md) when the taker is ready. One rule file per kind, one adapter.

| kind | PES | what he does |
|---|---|---|
| kick-off (`kick_off.hpp`) | `0x142137180` | after half a second passes to the mate nearest a spot 15 m back; in two match states plays it away the other way |
| goal kick (`goal_kick.hpp`) | `0x142136F00` | computer only: looks 1 s, takes a first choice, holds, takes a second, at last kicks it long |
| penalty (`penalty.hpp`) | `0x1421373A0` | after 1 s shoots |
| throw-in (`throw_in.hpp`) | `0x142137460` | the chosen man after 1.5 s, else the nearest free mate; waits 3 s (2 s if called) |
| corner (`corner.hpp`) | `0x142135EE0` | short 50 in 100 (side that builds up short) or 10, by the tick of the corner; else crosses after 3.5 s |
| free kick (`free_kick.hpp`) | `0x142136330` | after 3 s: shoots within range (farther with skill 8), else crosses from out wide, else passes short or long |

A free kick for which none of that finds a man waits: nothing more until 4 s have gone (2 s if he is called on); then he plays the first mate he can reach,
for the next 2 s only one the analysis rates as open; after that, or at once if called on, he gives it to the second man of a two-man free kick or hits it away.

PES oddities kept: a goal kick with no mate on the pitch still goes on to look; a kick-off pass with nobody to take it has no receiver written.

Of the choosers they ask (who the pass goes to), `0x142134FE0` and `0x142135430` are still PES's.

## Proof

UNPROVEN: not built, not compared.
