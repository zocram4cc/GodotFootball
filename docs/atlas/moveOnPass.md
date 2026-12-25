# moveOnPass.o (constant_player.bin)

**What it governs.** Not what its name says. Nothing here moves a man after his pass in open play. Two of its five values are read, and
only while play waits for a set piece: they stretch the pause before a man picks his next place.

**The strongest knobs:** none worth the name. `distMin` and `distMax` shift that pause by at most a third of a second.

**Traps**

- In open play the function that reads it is not asked: `1409CB1A0` takes 0.17 or 0.33 s of its own instead.
- The three values that sound strongest (`baseWaitFrame`, `adjustWaitFrame`, `continueFrame`) have no reader. The waiting times are
  in the exe.

## The calculation

`1409CA440`, asked by `1409CB1A0` when a man's place is chosen anew, in the set-piece state of the match only.

```
pause = 0.8 s + 0.33 s * clamp((distMax - d) / (distMax - distMin)) + 0 to 4 steps at random        d = way to his place, m
        but never longer than until 0.2 s before the taker's motion ends
special states of the team (seen in code, not named): 1.2 s;   0.6 s;   1.1 s minus up to 0.3 s for a man 8 to 14 m away
```

In words: a man who already stands near his place waits a little longer before he moves again than one who is far from it.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `adjustWaitFrame` | f32 | +0x0 | +0x8 | no reader found | - | No reader found. The random part is 0 to 4 steps in the exe. |
| `baseWaitFrame` | u32 | +0x4 | +0xc | no reader found | - | No reader found. The base is 0.8 s in the exe. |
| `continueFrame` | u32 | +0x8 | +0x10 | no reader found | - | No reader found. |
| `distMax` | f32, m | +0xc | +0x14 | live | `1409CA440` | From this way on nothing is added to the pause. Higher: more men wait the full time. |
| `distMin` | f32, m | +0x10 | +0x18 | live | `1409CA440` | Up to this way the full 0.33 s are added. |
