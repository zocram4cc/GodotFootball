# defence.o (constant_team.bin)

**What it governs.** Not known. The names would point to: the one against one of a defender (`matchUp...`), the cutting of passing lanes (`courseCut...`) and the doubling up on a carrier (`...Sand...`). That is no evidence. **Of its 36 values we found a
reader for one**, `maxWaitTime`, and that one belongs to the covering of the back line.

**The strongest knob:** `maxWaitTime`.

**Trap.** This is the object with the most tuning in vain: 28 of its values differ from stock in the installed file that we looked at. By all our search knows, 27 of them do nothing.
`matchUpLimitDistDefensiveAwareness...` do not make Defensive Awareness count for more.

**How we searched.** The object is asked for by its number in one place of the exe, `140631B60`. The number is not computed anywhere, no other function gets the pointer handed on, and in the memory of a running match
nobody but the table itself holds it.

**What decides instead**, with numbers of the exe: the distance to a marked man (docs/re/pes-re-defensive-shape.md 14.3: 2 m near the own goal, 6 m far up the pitch), pressing (docs/re/pes-re-press-eval.md), the
tackle ([tackle](tackle.md)).

## The calculation

`140631B60`, once per step for the two men who cover the one who goes at the carrier:

```
a covering man is to be exchanged for another:   wait = maxWaitTime * clamp((50 - fit) / 40)       steps
fit = mean of a value from 0 to 99 of each of the two (140A61F40): worked out from the man, the team's manager and the position he plays
```

In words (that this is the game's Team Spirit or its kin is not proven): in a team that plays together well the cover changes hands at once; in one of strangers it takes up to `maxWaitTime` steps, during which nobody covers.

## For the patch

Worked out from the code with the installed values. What it changes over a whole match is known only where this page says *measured*.

| installed | what the code makes of it | other values |
|---|---|---|
| `maxWaitTime` 34.5 | A twelfth of a second longer until a badly fitting pair changes the cover. |  |

27 more changed values have no reader; that they change nothing was proven by a match with nonsense in them.

## Fields

@fields
maxWaitTime | live | steps | Delay of a change of cover in a badly fitting team. Higher: holes open longer. Nothing for a fit of 50 and more.
* | dead | | No reader found.
@end
