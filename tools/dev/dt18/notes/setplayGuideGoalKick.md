# setplayGuideGoalKick.o (constant_match.bin)

**What it governs.** Almost nothing. It is fetched for goal kicks, while `goalKickMode` is 1; else the middle free kick object is taken, but the kick does not use what it holds.

**The one knob that works:** `speed.kickPowerParameter.debugParameter`. From 0 up it takes the place of **every** taker's Kicking Power at these
kicks, both teams. At stock it is -1: off.

**Trap.** All names here sound like the free kick's own tuning: speed, rise, side spin, back spin. Changing them changes no kick.

**Why, and what decides instead:** see [setplayGuideFreeKickNear](setplayGuideFreeKickNear.md); it holds for all five objects.

## For the patch

Worked out from the code with the installed values. What it changes over a whole match is known only where this page says *measured*.

| installed | what the code makes of it | other values |
|---|---|---|
| all changed values | **Nothing**: they are copied and never looked at. | The length of goal kicks is in [goalKick](goalKick.md). |

## Fields

@fields
gage | void | | Copied, never used.
rot.* | void | degrees, m | Goes into the two points nobody reads.
speed.kickPowerParameter.debugParameter | gated | ability points | -1, stock: off. 0 to 99: the Kicking Power of every taker here. In `140816DB0`: `KP = clamp((value - 40) / 55)`, worth up to 7 km/h for a long ball and up to 20 km/h of the limit for a shot at goal.
speed.* | void | | Copied, never used. The speeds are in the exe.
spin.* | void | | Copied, never used. The spin is computed in `14081CBE0` with numbers of the exe.
@end
