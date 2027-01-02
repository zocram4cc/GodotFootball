# defender_search: what the defenders' modules ask before they act

| PES | question | asked by |
|---|---|---|
| `0x140697560` | Where does a man go to cover this receiver? | `defender_cover` |
| `0x140A51D50` | Has the man with the ball a free way? | `defender_press`, `match_up` |
| `0x1405BEBD0` | Where will the ball be met? | `defender_tackle` |
| `0x140A50E00` | Is there a man with the ball to go for, and who? | `defender_tackle` |
| `0x14063FDC0` | Where is the play? | `defender_press`, `line_places` |
| `0x140972870` | Does he slide at the carrier now? | `defender_tackle` |
| `0x140531E00` | Which man faces the other side's carrier? | `defender_press` |

`numbers.hpp` holds the distances and angles, `rules.hpp` the rules that need only numbers, `pes_adapter.cpp` the reading of PES.

## How they decide

* **Free way** (`0x140A51D50`). Only if the man with the ball (or next at it; a loose ball must be within 10 m of him) faces the way his team
  attacks, within 85 degrees. Then the other team's men are gone through from the nearest on, out to 6 m (10 m when that team's attack level is
  4), and only those ordered to receive a pass, to sandwich or to match up count. One within 60 degrees of the way blocks it, as does one within
  90 degrees and 2 m. When the other team attacks hard (level 3 or more), five seconds must also have passed (`0x140A74EC0`).
* **Cover point** (`0x140697560`). A point from `0x140697050`, moved a few metres along an angle it names. If that lands wider than both the
  receiver (a tenth of a second ahead) and the ball, it is drawn in to the nearer of the two.
* **Ball to meet** (`0x1405BEBD0`). The forecast ball. While the carrier is in a move that will turn the ball away (more than 22.5 degrees), the
  ball of the move's end is taken instead, led up to 0.2 m along the move.
* **Man to go for** (`0x140A50E00`). Nobody if his own side has the ball, or if the ball has got 3.5 m (4.2 m if he is pressing) away from the
  carrier and he is the nearer to it.

## Proof

UNPROVEN: not built into a match, not compared with PES's own.
