# centering.o (constant_player.bin)

**What it governs.** Little. The cross is made almost wholly by numbers in the exe; this object adds a few corrections to them and
some switches.

**The strongest knobs**

1. `adjustSpeed`: the speed with which an ordinary cross arrives.
2. `adjustAngle`: how steeply it leaves.
3. `isValid_lowLob` and `isSkillLowLob`: whether the low cross exists, and for whom.
4. `adjustSpeedHigh`, `adjustAngleHigh`: the same two for the high cross. Both are 0 at stock, so nobody notices them.
5. `allowAngleWidth[]`: how strictly the human's stick is obeyed.

**Traps**

- 24 of 40 values have no reader we could find: among them all limits of the crossing zone (`limit*`), the curve of the cross
  (`centeringCurve*`), the maximum speeds (`centeringMaxSpeed*`), the gauge (`adjustGage*`) and `adjustSpeedGrounder`.
- The fields that work are **corrections**, not values. `adjustSpeed` 10 does not mean 10 km/h.
- `allowAngleWidth[3]` is for full assist and for the computer, and holds 180: no limit.

## The cross in numbers of the exe

Seen in code, `14080FA80` (launch), `14069AE40` (angle), `14069B350` (speed while planning). `d` is the distance from ball to target.

```
angle   = 12.3 + 3 * clamp((55 - d) / 40) + adjustAngle                          deg
          23   + 3 * clamp((55 - d) / 40) + adjustAngleHigh                      high cross
arrival = 65 + 8 * clamp((d - 15) / 25) + adjustSpeed                            km/h
          50 + 8 * clamp((d - 15) / 25) + adjustSpeedHigh                        high cross; never below 36
```

In words: the game first picks how steep and how hard the cross should come, both hardly dependent on the distance, and then
searches for a launch that does it. The two fields per kind are added to those picks.

- The angle is where the search starts; it may move from 5 degrees below to 8 degrees above (`14086B690`).
- The launch is capped at 90 km/h plus what the motion allows for good crossers, never above the limit of `14071ECF0`.
- The ball meets the target at his height plus 10 cm, at most 2.56 m.
- The ground cross uses none of this object: 70 to 92 km/h while planning, 85 as cap.
- Whom the computer crosses to and when is in docs/re/pes-re-carrier-ai.md 4.4 (the Cross plan, 40 to 80 percent).

## For the patch

Worked out from the code with the installed values. What it changes over a whole match is known only where this page says *measured*.

| installed | what the code makes of it | other values |
|---|---|---|
| `allowAngleWidth[]` 12.5 / 24.5 / 47.5 | At every assist level the cross of a human goes to a man somewhat more readily, against the stick. | 0 at the lowest level for a cross that only follows the stick. |
| `adjustAngle` 2.1, `adjustSpeed` 9.84 | Not to be told from stock. | A change that is felt: `adjustSpeed` by 5 and more, `adjustAngle` by 3 and more. |

18 more changed values have no reader.

## Fields

@fields
### Speed and height
adjustSpeed | live | km/h | Added to the wished arrival speed of the ordinary cross. Higher: whipped, hard to clear, hard to head on target. Lower: floating.
adjustSpeedHigh | live | km/h | The same for the high cross, and added to its speed when the computer judges whether the ball gets there in time (`14069B350`).
adjustAngle | live | deg | Added to the launch angle of the ordinary cross. Higher: over the first defender, slower. Lower: cut out at the near post.
adjustAngleHigh | live | deg | The same for the high cross.
adjustSpeedGrounder | dead | | No reader found; the ground cross has its speed in the exe.
centeringMaxSpeed* | dead | | No reader found.
centeringCurve* | dead | | No reader found.
### The low cross
isValid_lowLob | live | | Off: the low whipped cross never happens.
isSkillLowLob | live | | On: only with the skill Low Lofted Pass. Off: everybody may, if place and angle fit (18 to 50 m, from outside the box, within 75 degrees of facing).
forceLowLob | off | | On: the skill, distance and angle tests are skipped and every normal cross from the zone is tried as a low one.
### Aiming (human players)
allowAngleWidth[] | live | deg | By assist level. A new target that lies further from the stick than this is refused if it is also further off than the present one. Lower: the cross follows the stick. `[3]` is for full assist.
stickTest | live | | Off: the stick has no part in choosing the point; `allowAngleWidth` is not asked.
gageTest | live | | Off: neither stick nor gauge set the wished point of the cross.
searchTest | live | | On: the man is searched around the point from stick and gauge, everywhere on the pitch. Off: around a point 12.5 to 50 m away, only near the opponent's box.
searchTest2016 | live | | On: men are weighed by where they will be a third of a second later. Off: by distance and angle now.
adjustSearchAngleRate[] | dead | | No reader found.
adjustStartPointRate[] | dead | | No reader found.
adjustGage* | dead | | No reader found.
limit* | dead | | No reader found.
search*Dist | dead | | No reader found. The search has 12.5 and 50 m in the exe.
debugDisp | gated | | Two functions read it to draw help lines; nothing of the play hangs on it (not proven from what follows the reads).
debugDisp_searchBasePoint | dead | | No reader found.
@end

## Worth measuring

`adjustSpeed` 10 against 30, `adjustAngle` 2 against 15 (arrival speed and peak of crosses). `isSkillLowLob` 0.
