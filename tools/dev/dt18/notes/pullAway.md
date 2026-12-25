# pullAway.o (constant_team.bin)

**What it governs.** Not known. The name would point to: the forward who drifts away from his marker. That is no evidence. **Only one of its 15 values is read**, the switch `eyeOff`.

**The strongest knob:** `eyeOff`, off at stock.

**Trap.** All distances and angles here (`angleDiff`, `checkBallDist`, `checkLastLineDist`, `checkZ`, `lastLine...`) have no reader, with or without `_good`. Whether a man pulls away is decided with the exe's own numbers.

## The calculation

`14061E2E0`, asked for a forward while his team attacks:

```
eyeOff on, and
his nearest marker is a man of the back line, within 4 m across and not deeper than 8 m from the last line
he is within 30 m of the ball and not more than 18 m across from it
he does not already sprint towards the ball's side
->  he goes out of that marker's sight
```

In words: on, a forward next to a centre back drifts behind his back when the ball is near enough for a cross or a through ball. The numbers are the exe's.

## For the patch

Worked out from the code with the installed values. What it changes over a whole match is known only where this page says *measured*.

| installed | what the code makes of it | other values |
|---|---|---|
| `eyeOff` on | Forwards near a centre back slip out of his sight when a cross or a through ball is near. |  |

9 more changed values have no reader.

## Fields

@fields
eyeOff | live | switch | On: forwards leave the sight of their marker. More space for headers and through balls.
* | dead | | No reader found.
@end

## Worth measuring

`eyeOff` 1 against 0 (shots from inside the box).
