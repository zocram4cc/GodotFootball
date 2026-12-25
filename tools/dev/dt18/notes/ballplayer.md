# ballplayer.o (constant_player.bin)

**What it governs.** Not how a man dribbles. It is a **table of measurements**: how far the ball runs when a man at one pace touches it and turns by so many degrees to another pace. The computer's carrier looks into it to see whether his way is free.
With 18,772 values it is by far the largest object and one of the least important.

**The strongest knobs**

1. `TurnData[].p1_length_min` in the groups 1, 5, 9, 13, 17 (going on at a run): how much free room the computer wants before it runs with the ball.
2. The same in the groups 3, 7, 11, 15, 19 (going on at a sprint), but only above 15 m; no value of the table is.

**Traps**

- **It does not change the touch.** The ball goes where the motion and [dribble](dribble.md) send it. Different values only make the computer judge wrongly.
- **Half of the table is never looked at**: the code asks only for "goes on at a run" and "goes on at a sprint".
- Of the 13 values of each row, 4 are read. The `max` and most `min` and all `left`, `right` are not.
- `touch0[]` and `Feint.*` have no reader.
- Group 9 (from the pace 3 to a run) holds only zeros, also in the stock game: from that pace the computer thinks the ball stays at his feet and needs no room.

## How the table is laid out

20 groups of 72 rows. A row is a turn, in steps of 5 degrees from 0 to 355. The group is the pace before and after:

| before \ after | 2 | 4 (run) | 3 | 5 (sprint) |
|---|---|---|---|---|
| 2 | 0 | **1** | 2 | **3** |
| 4 | 4 | **5** | 6 | **7** |
| 3 | 8 | **9** | 10 | **11** |
| 5 | 12 | **13** | 14 | **15** |
| 0, standing | 16 | **17** | 18 | **19** |

Row number = group * 72 + turn / 5. Only the groups in bold are read. The paces are the game's `kind0` and `kind1`; 4 is run and 5 sprint by the length of their touches (not proven).

## The calculation

`14063D3C0`, `14063DA00`:

```
where he touches the ball next = in the ball's way,  max(p0_length_mle, way it already ran) * (ball's speed / p0_speed_average)
where it lies after that touch  = from there in the new direction turned by p1_angle_mle,  p1_length_min m farther
```

`14212F1C0`, the choice of the computer's carrier between running into the free lane and staying close to the ball:

```
run:      free room in that direction >= 1.2 * that length,   and 12 m at least            (the 12 m are in the exe)
sprint:   free room >= 1.2 * max(15 m, that length),   no team-mate near its end            (14212E970; the 15 m are in the exe)
```

In words: since no value of the table is above 10 m, the exe's 12 and 18 m decide nearly always. **To make computer carriers run more or less at open space, this table is the wrong place;** the numbers are in the exe.

## Fields

@fields
Feint.* | dead | | No reader found.
TurnData[].p0_length_mle | live | m | How far the ball runs before the next touch. Higher: he expects to turn later.
TurnData[].p0_speed_average | live | km/h | Speed of the ball for which that holds.
TurnData[].p1_angle_mle | live | degrees | Direction of the ball after the touch, against the turn wanted.
TurnData[].p1_length_min | live | m | How far it runs then. Higher: he wants more room.
TurnData[].* | dead | | No reader found.
touch0* | dead | | No reader found.
@end
