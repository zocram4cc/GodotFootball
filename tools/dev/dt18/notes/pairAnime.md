# pairAnime.o (constant_team.bin)

**What it governs.** Not known. The names would point to: the shoulder to shoulder of two men. That is no evidence. **What is left of it is the shielding**: when a man with the ball puts his body between it and an opponent by himself.

**The strongest knobs**

1. `protectAuto1` to `protectAuto5`: the five situations in which he shields without a button.
2. `protectDribbleTouchNum`: for how many touches of a dribble he may do so.

**Traps**

- All of `decideTiming...`, `moveContact...`, `stopContact...`, `stamina...`, `highballEnable` have no reader: 27 of 34 values. When a duel is decided, and who wins it, is in [contact](contact.md) and in the exe (docs/re/pes-re-contact.md).
- In the installed file that we looked at, all 17 changed values are among these.

## The calculation

`14077A240`, `140779770`, for a man and the opponent next to him, ball in play, both upright:

```
only if the ball is within 22 m of the shielding man (exe), and no cut of the last 0.4 s
protectAuto1:  the opponent is nearer than 4 (exe) and in front
protectAuto2:  he dribbles or traps, the ball is quick, and the opponent comes from the side the ball goes to (within 20 degrees)
protectAuto3:  he dribbles or traps, and the opponent comes from another side
protectAuto4:  the ball belongs to nobody, and he is within 19 of it
protectAuto5:  the ball rolls slowly past him at 10 to 45 km/h, and he is nearer to it than the opponent
protectButton: a human shields only while he holds the button. Off at stock
```

In words: switched off, men let themselves be pushed off the ball more easily, but turn and pass sooner. The units of the exe's 4, 19 and 22 are not certain; metres squared fits (not proven).

## For the patch

17 values are changed (`decideTiming.moveSec` 0, `stamina.effect` 0.86 and others), for earlier decisions and heavier legs. By all we know none of it reaches the match.

## Fields

@fields
protectAuto* | live | switch | See above.
protectButton | live | switch | See above.
protectDribbleTouchNum | live | touches | 0 switches the shielding out of a dribble off. Higher: longer.
* | dead | | No reader found.
@end
