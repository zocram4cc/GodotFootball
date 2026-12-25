# Readable C++: where the men without the ball belong

PES's own rules for the shape of a team, rewritten by hand in place of translated functions. What each module decides, and what every setting of the coach
changes, is in its README; this page says how they hang together and what is left.

## How PES places a team

Every logic frame PES draws the shape of each team for one of two phases, without and with the ball by turns (`0x1405EC600`, called by `0x14051D9E0`). It loads the
formation the coach drew for that phase (kick-off, with the ball, without it; `0x1404F5F10`) and then goes through these steps:

| step | PES | state |
|---|---|---|
| where the ball counts to be, at dead balls the place the team lines up by | `0x1405F95A0` | translated |
| how far each line reaches as drawn | `0x1405FA7C0` | [line_width](../../src/pes/line_width/README.md) |
| the heights of the three lines | `0x1405FBCB0` | [team_lines](../../src/pes/team_lines/README.md) |
| widths with the ball, and a first width without it | `0x1405FBE10` | line_width |
| who goes up front when all attack, who is the target of long balls, who stays before the back line | `0x1405FC860`, `0x1405FC500`, `0x1405FC2F0` | translated |
| **without the ball** | `0x140681FF0` | translated frame |
| who stands in which line, and swapping back | `0x1405CC070`, `0x1405CE4F0` | translated |
| widths | `0x140688300` | line_width |
| places within the lines | `0x140682770` | [line_places](../../src/pes/line_places/README.md) |
| the back line made anew from the men who are back | `0x140687A80` | translated, called by line_places |
| neighbours swap | `0x140685800` | translated |
| midfielders fill gaps (`spaceCoverRate`) | `0x140686190`, `0x140687310` | translated |
| midfielders into the pass course | `0x1406847C0` | translated |
| neighbours keep together (`limitBesideWidth`) | `0x140683DB0` | translated |
| wide midfielders wait, wing back, Containment Area Wide, the outer midfielder behind his full back, Counter Target | `0x140684390`, `0x140685D70`, `0x140682540`, `0x1406853F0`, `0x1406850E0` | translated |
| **with the ball** | `0x14067B640` | translated |
| full backs go up, the far side comes in, the near side opens, the width | `0x14067ECC0`, `0x14067BC10`, `0x14067D6D0`, `0x140680980` | translated |
| support: who helps, and the search for a free place | `0x1405DB800`, `0x1405EB980`, `0x1405EBCA0`, `0x1405E9F50` | translated |
| the helper's distance, the cost of a place | `0x1405E0C60`, `0x1405E05C0` | [support](../../src/pes/support/README.md) |
| places at restarts | `0x1405F4AF0` | translated |

Runs into depth and overlaps are chosen elsewhere (`0x140525530`, `0x140602060`; [pes-re-off-ball](../re/pes-re-off-ball.md)); all of that is still translated.

`src/pes/team_shape.hpp` holds the memory these steps share. PES works on a copy of the team: the lines read from the team itself are those of the last frame, those
read from the copy are the new ones.

## Proof of the whole

Besides each module's own proof: one whole match (757 against 721, seed 7, 39,270 frames, 0:1) is the same with these functions and with PES's, byte for byte.

## The next step

`0x140681FF0` and what it still calls: about 22 KB of machine code, the pieces listed above in the order they run. Start with the small ones (`0x1406850E0`, `0x1406853F0`,
`0x140682540`, `0x140684390`), then `0x140683DB0`, `0x140685800`, `0x140686190`. `0x140685270` never does anything: the concept it waits for cannot start. After that the same
with the ball from `0x14067B640` (25 KB), where Attacking Area, Positioning and the playing styles come in, and then the support search (88 KB seen in play).

## Corrections to earlier pages

- `defenceFormationTest2` does not mirror the opponents' places (docs/atlas/basePosition.md on its branch): it keeps a team with a fluid formation closer to what its
  own coach drew for play without the ball.
- `overlap.o` and most of `support.o` have no reader; support is worked out in the program.
