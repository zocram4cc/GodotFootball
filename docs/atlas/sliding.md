# sliding.o (constant_player.bin)

**What it governs.** How far the motion of a sliding tackle is bent and carried towards the ball. Not who slides and when: that is in the exe.

**The strongest knobs:** `animeAdjustLimitAngle` and `animeAccelLimitSpeed`.

**Traps**

- `animeAdjustLimitAngle` is degrees **per step** of the motion, not in all. 0.75 to 1 looks like nothing and is a third more.
- The help of `animeAccelLimitSpeed` fades with the slider's own speed: whole up to 22 km/h, none from 28 on. A sprinter's slide is not helped.
- `animePlaybackSpeed...` have no reader.

**What the exe decides** (docs/re/pes-re-defender-decisions.md 3): the computer slides only from its third difficulty tier up; the ball must be within 4.0 m plus 0.8 m for each of up to
three levels (Destroyer, aggressive team settings, under 30 percent stamina); never while a team-mate slides; hardly in his own penalty area.

## The calculation

```
140786E50:  bend = animeAdjustLimitAngle * steps;    * 1.5 when the carrier turns to the side the slider has to reach
140788DA0:  help = animeAccelLimitSpeed * clamp((28 - speed) / 6)  +  2 * clamp((Ball Winning - 40) / 59)^2        km/h
140785BF0:  the braking side of one kind of slide: less by animeAccelLimitSpeed * clamp((28 - speed) / 14.5)
1407876C0:  speed < animeEnterSpeed: the slide from a trot,  else the one out of a run
```

In words: the slide can be steered a little and drawn a little; Ball Winning adds up to 2 km/h of its own.

## For the patch

Worked out from the code with the installed values. What it changes over a whole match is known only where this page says *measured*.

| installed | what the code makes of it | other values |
|---|---|---|
| `animeAccelLimitSpeed` 4, `animeAdjustLimitAngle` 1 | Slides get twice the help towards the ball and bend a third more after a carrier who cuts away: more of them reach it. |  |

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `animeAccelLimitSpeed` | f32, km/h | +0x0 | +0x8 | live | `140785BF0`, `140788DA0` | Help towards the ball. Higher: slides win more and glide more. |
| `animeAdjustLimitAngle` | f32, degrees a step | +0x4 | +0xc | live | `140786E50` | Bend. Higher: a slide follows a carrier who cuts away. |
| `animeEnterSpeed` | f32, km/h | +0x8 | +0x10 | live | `1407876C0` | Border between the two kinds of slide. |
| `animePlaybackSpeedHighest` | f32 | +0xc | +0x14 | no reader found | - | No reader found. |
| `animePlaybackSpeedLowest` | f32 | +0x10 | +0x18 | no reader found | - | as the row above |
