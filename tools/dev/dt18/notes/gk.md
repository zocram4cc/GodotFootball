# gk.o (constant_player.bin)

**What it governs.** The goalkeeper's reaction time, how far his saving motions may be turned to reach a ball, when he collapses onto it, and
to whom and how far he throws or punts.

**The strongest knobs**

1. `waitTimeAddMin` and `waitTimeAddMax`: how long he stands still after a shot, a pass or a deflection.
2. `anime.collapsingElapsedTime`: up to when he may still drop onto a hard close shot, and when he is allowed to handle the ball at all.
3. The seven `...AdjustAngleLimit`: how far off the motion's own direction he can still save.
4. `throwRange...` and `lowPantKickRange...`: the distances of his passes out of the hands.

**Traps**

- `anime.contactDeflectDist` **does nothing below 1**. The code takes the larger of the value and 1.0 m. Stock is 0.5; anything up to 1 is
  the same.
- Goalkeeper Awareness counts oddly for the reaction time: 40 to 90 are pressed together into 73 to 90. So awareness 40 is hardly worse than
  90, but 39 is far worse than 40, and 91 to 99 gain in full again.
- Which speed he can hold is **not** here. Catch, punch or parry is decided by numbers in the exe (below). `catchHoldBallSpeed` only chooses the
  motion.
- `basePosRateClassicalGk` and `basePosRateOffensiveGk` have no reader, though installed values differ from stock. The playing styles do
  not get their position from here.
- `throwRangeLong...` is for keepers with the skill Long Throw only, `lowPantKick...` for those with Low Punt only. The other men use the normal
  throw.

## The calculation

### Reaction time, `1404FDD20`

Asked for every man once per kick, touch or deflection. This is the keeper's branch; he does not decide anything new until the time is over.

```
a     = GK Awareness;   40 to 90:  a = 73 + (a - 40) / 3
wait  = waitTimeAddMin + (waitTimeAddMax - waitTimeAddMin) * (99 - a) / 100 + 8        in 1/60 s
        + 2 for some shots;   at most 1 second
        halved when the kicker is farther than 8 m and it is not a shot
        + a share by the level of the computer, if his team does not have the ball
```

In words: eight sixtieths are always there; the two values add the rest, almost only `waitTimeAddMin` for a good keeper. With the stock values a keeper of
99 waits 12 sixtieths (0.20 s), one of 75 about 14, one of 39 already 22.

### How far a save may be turned, `140759DC0`

Asked when a saving motion is chosen and laid onto the ball. Each kind of motion hands in its limit:

```
turn = angle between the motion's own reach and the ball, cut to  -limit .. +limit
limit: catch catchAdjustAngleLimit,  punch punchAdjustAngleLimit,  block blockFar...,  snap under snapUnder...
       scoop out: scoopOutNear... for the near ones (first two reaches, first two heights), else scoopOutFar...
       deflect: deflectAdjustAngleLimit;  90 for one outcome;  * 0.8 for one reach
the exe overrides: 90 after some orders;  45, 60 or 120 for single motions;  at most 45 for some balls
```

In words: with a small limit the hand passes the ball when the motion does not fit; with a large one the body is swung round to it and it looks turned.

### Catch, hold, drop, `140750B50`, `140771C50`, `14074D000`

```
collapse:  ball slower than collapsingBallSpeed                                                     -> he drops onto it
           else only while the time since the kick < collapsingElapsedTime + 0.1 * clamp((GK Reflexes - 40) / 59)
hold:      ball at least catchHoldBallSpeed fast, close to the body                                 -> a motion that takes it to the chest
deflect:   an opponent within contactDeflectAngle ahead and within the larger of 1 m and contactDeflectDist at the touch
                                                                                                    -> he pushes it away and does not catch
```

In words: a keeper only drops on a hard shot in the first instants after it is struck, a little longer with good reflexes; and with an attacker
at his hands he does not try to catch.

### Hands or not, `140586A10`: numbers of the exe

```
before 2/3 * collapsingElapsedTime since the kick (own touches excepted): not yet, wait
catch   if speed < f * (60 + c * (10 + 20 * clamp(distance / 20)))      km/h       c = GK Catching / 99,  f = 1, 1.1 or 1.2
punch   if speed < 80 + 30 * c
else    parry
```

In words: from close in even the best catcher holds only about 70 km/h, from 20 m about 90. dt18 has one say in this: the waiting time at the start.

### Throwing and punting for the computer, `142111DB0`

```
1. skill Long Throw:  a man between throwRangeLongMin and throwRangeLongMax,  nearest opponent at least checkFreeRangeGKLongThrow (+ 8 for one
                      tactic) from him                                                             140509F60
2. skill Low Punt:    a man between lowPantKickRangeMin and Max,  free by checkFreeRangeLowPantKick     14050A210
3. else               a man between throwRangeNormalMin and Max;  refused when an opponent will be within 14 m of him in half a second while
                      another stands within 8 m of the keeper                                      14050A4A0
always: at most 80 degrees off the way forward
```

In words: the lists are gone through from near to far, and among several free enough the **less** free one is taken. A higher free range therefore makes
him not only choosier, it changes the man.

### A human's throw, `1409CF430` and `1409CF9E0`

```
length = throwRangeNormalMin + (Max - throwRangeNormalMin) * gauge       Max = throwRangeLongMax with the skill Long Throw, else throwRangeNormalMax
```

## For the patch

Worked out from the code with the installed values. What it changes over a whole match is known only where this page says *measured*.

| installed | what the code makes of it | other values |
|---|---|---|
| `waitTimeAddMin` 4.85, `waitTimeAddMax` 25.15 | Every keeper reacts a seventieth of a second later than in stock, one with GK Awareness 40 a twentieth. | For keepers who are beaten more often, `Min` 10 and more is felt. |
| all `...AdjustAngleLimit` a quarter lower | Keepers turn less into the ball during a save: more natural, less reach. |  |
| `anime.contactDeflectDist` 0.295 | **Nothing**: below 1 the code does not use it. The same holds for stock's 0.5. | 1.2 and more so that he pushes the ball away with an opponent close by. |
| `anime.collapsingElapsedTime` 0.44, `...BallSpeed` 10 | He drops on close shots for longer after the kick, but his hands begin later, at two thirds of that time. |  |
| `throwRange...`, `lowPantKickRange...` | All ranges a tenth to a quarter shorter: he looks for nearer men. |  |

## Fields

@fields
anime.blockFarAdjustAngleLimit | live | degrees | Turn allowed to a block. For all blocks, near ones too. Higher: reaches more, looks more turned.
anime.blockNearAdjustAngleLimit | dead | degrees | No reader found. Near blocks use `blockFar...`.
anime.catchAdjustAngleLimit | live | degrees | Turn allowed to a catch.
anime.catchHandSideElapsedTime | void | s | The function that reads it, `140771CA0`, says yes to certain catches while less than this time has passed. It is entry +0x148 in the table of the catch class; its neighbours are called from the keeper's code, this one nowhere we found.
anime.catchHoldBallSpeed | live | km/h | From this speed on a close ball is taken to the body. Higher: more catches with the hands only. It does not decide whether he holds it.
anime.collapsingBallSpeed | live | km/h | Slower balls may always be dropped on. Higher: he drops on more of them, however late.
anime.collapsingElapsedTime | live | s | Time after the kick in which he can still drop on a faster ball, and two thirds of it the time before which he handles nothing. Higher: more drops on close shots, but slower hands.
anime.contactDeflectAngle | live | degrees | Half width of the sector in front of him in which an opponent makes him push the ball away. Higher: fewer catches in a crowd.
anime.contactDeflectDist | gated | m | Only above 1. See the traps.
anime.contactDeflectTest | dead | | No reader found.
anime.deflectAdjustAngleLimit | live | degrees | Turn allowed to a parry.
anime.physicalDeflectTest | dead | | No reader found.
anime.punchAdjustAngleLimit | live | degrees | Turn allowed to a punch.
anime.scoopOutFarAdjustAngleLimit | live | degrees | Turn allowed to a far scoop.
anime.scoopOutNearAdjustAngleLimit | live | degrees | Turn allowed to a near scoop.
anime.snapUnderAdjustAngleLimit | live | degrees | Turn allowed when he snaps down on a ball under him.
basePosRateClassicalGk | dead | | No reader found.
basePosRateOffensiveGk | dead | | No reader found.
checkFreeRangeGKLongThrow | live | m | Free space a man needs for a long throw. 0 at stock: anybody.
checkFreeRangeGKNormalThrow | dead | | No reader found. The normal throw is checked with 14 m and 8 m in the exe.
checkFreeRangeLowPantKick | live | m | Free space a man needs for a low punt.
lowPantKickRangeMax | live | m | Farthest man for a low punt.
lowPantKickRangeMin | live | m | Nearest man for a low punt.
throwRangeLongMax | live | m | Farthest man for a long throw, and a human's longest throw with the skill.
throwRangeLongMin | live | m | Nearest man for a long throw of the computer's.
throwRangeNormalMax | live | m | Farthest man for a normal throw, and a human's longest throw without the skill.
throwRangeNormalMin | live | m | Nearest man for a normal throw, and a human's shortest throw.
waitTimeAddMax | live | 1/60 s | Weight of missing awareness. Higher: weak keepers react later; for one of 99 it does nothing.
waitTimeAddMin | live | 1/60 s | The same for every keeper. Higher: all react later, more goals from close shots.
@end

## Worth measuring

`waitTimeAddMin` 4.85 against 20 (goals per shot). `anime.contactDeflectDist` 0.3 against 1.0: the code says the same match, and 0.3 against 3.0: not.
