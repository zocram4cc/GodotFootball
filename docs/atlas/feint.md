# feint.o (constant_player.bin)

**What it governs.** One switch that swaps the whole handling of the close dribble, and one test value.

**The strongest knob:** `infinityDribble`. It is asked in 22 functions.

**Traps**

- "Infinity" is no endless dribble. The switch chooses between two sets of rules for the ball at the feet: on is the dribble of this game with
  the right stick, off the one it replaced, whose code is still there. Off is not a tested state: some of the right stick's orders then lead nowhere.
- `test_personal_feint` 1 gives some feints to every man that otherwise only a man with the skills or one certain feint number may do.

## What the switch changes

Seen in code; each line is one place.

| where | on | off |
|---|---|---|
| `1408B6460`, the human's order | the slow-down button gives the ordinary dribble; with the right stick moved the careful one | the slow-down button gives the careful dribble |
| `1408B6810`, `1408B6B50` | not asked | standing still over the ball by button without the stick |
| `1408B6BD0`, `1408B52F0`, `1408B5400` | the right stick's feints, two of them only here; no waiting time between two of the same kind | two feint orders more, with a waiting time |
| `1407B2D60`, `1407C00F0`, `1407C44A0` | touches of the right-stick dribble | the older slow touches |
| `1407A5CC0`, `1407A7E40`, `1407AF9B0`, `1407A8F60`, `1407AD150` | half-stick touches are tried first; more motions of the stumble are allowed | the touch ends without them |
| `1407AA4E0` | a new touch is refused to a man in the right-stick dribble | allowed |
| `1407D5EB0`, `1407F5930` | no feint out of a stand without the stick; another exit from a feint | |
| `1407DD8D0`, `1407DDD10` | feints also from a slow side-back step below 9 km/h | not |
| `1409323D0`, `140A76440` | the computer uses it too, near the opponent's area; the ball is not given up as quickly while it lasts | not |

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `avoidCheck` | bool | +0x0 | +0x8 | no reader found | - | No reader found. |
| `infinityDribble` | bool, switch | +0x1 | +0x9 | live | `1406DEB80`, `1407A5CC0`, `1407A7E40`, `1407A8F60`, `1407AA4E0`, `1407AD150` and 16 more | See the table. Leave it on. |
| `neutralMoveToSlideLevel` | u32 | +0x4 | +0xc | no reader found | - | No reader found. |
| `test_personal_feint` | u32, 0 or 1 | +0x8 | +0x10 | live | `1407D9570`, `1407D9F90`, `1407DA3C0`, `1407DDD10` | 1: a few feints without the skills they need (`1407D9570`, `1407D9F90`, `1407DA3C0`, `1407DDD10`). |
