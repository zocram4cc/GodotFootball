# subConcept.o (constant_team.bin)

**What it governs.** Which of the 48 **team moves** of the game may happen: one-twos, overlaps, counters by the wing, layoffs, pressing in groups. Each value is one switch. Besides, whether the other men ask for the ball meanwhile.

**The strongest knobs**

1. The switches of the moves that fit your teams' tactics: a move runs only for the setting in the table.
2. 33 `ForeCheckPress` and 36 `TransitionChase`: the pressing in groups of a Frontline Pressure team.
3. `subConcept_passRequest_off`.

**Traps**

- The names in the file are bare numbers. The table says which is which; the names are the game's own, from the class names in the exe.
- **14 of the 48 do nothing**: two numbers are empty (20 and 47), and twelve moves can never start, because their start test, or the test of the tactics, is a function that always says no. `DoublePress` is among them, the only move of Pressuring: Aggressive.
- Only one attacking move runs at a time. More moves switched on means the ones with the lower number take the place of the others: the search goes from 0 upwards.
- Weak difficulty levels have none of them at all (a line in the exe's table of the levels).

## The calculation

`140579840`, once per step and team:

```
for number 0 .. 47:
    skipped if   subConcept[number] < 1
    0 to 32 only with the ball, 33 to 47 only without
    skipped while another attacking move runs that cannot be interrupted
    skipped if the team's tactics are not the ones of the move
    starts if its own test of the situation says yes;   ends after at least 0.1 s when its end test says yes
```

In words: 0 forbids the move, 1 allows it. A higher number does not make it more frequent.

`140961860`, `140992EC0`, `1409AD830`, `1409B88D0`, when a man without the ball chooses his run:

```
subConcept_passRequest_all_off on                        a man who takes part in no move does not ask for the ball
subConcept_passRequest_off on, and any move is running   the same, only meanwhile
```

In words: on, the men beside the move leave the ball to those in it. Fewer options for the carrier.

| number | move | tactics | can start |
|---|---|---|---|
| 0 | PossessionMfJoinDefenceLine | Possession Game | never |
| 1 | ChangeTriangle | Flexible | yes |
| 2 | CounterAfterGkCatch | Counter Attack | yes |
| 3 | SideCounter | Counter Attack | yes |
| 4 | ReverseSideCounter | Counter Attack | yes |
| 5 | FastCounter | Counter Attack | never |
| 6 | LongPassFlick | Long Pass | yes |
| 7 | LongPassLayOffAndToSide | Long Pass | yes |
| 8 | LongPassLayOffAndBreakthroughToDefenceLine | Long Pass | yes |
| 9 | LongPassLayOffAndShoot | Long Pass | yes |
| 10 | EarlyCross | Long Pass | yes |
| 11 | OneTwoPassFromSideToCenter | Short Pass | yes |
| 12 | PassAndGoTriangle | Short Pass | yes |
| 13 | ForwardPassAndLayOff | Short Pass | yes |
| 14 | OneTwoPassCutIn | Short Pass | yes |
| 15 | SupportBackOneTwo | Short Pass | never |
| 16 | PenetrateInsideOneTwo | Short Pass | yes |
| 17 | ToCenterDecoySide | Centre | yes |
| 18 | SpaceRunRelaySquarePass | Centre | yes |
| 19 | DisorderByOneTwo | Centre | yes |
| 20 | (empty) | | no |
| 21 | CreateSpaceOneTwo | Short Pass | yes |
| 22 | SideChangeToWeakSide | Wide | yes |
| 23 | SpaceRunToCenterForCreateSideSpace | Wide | yes |
| 24 | SideOverlapAndSupport | Wide | yes |
| 25 | SideOverlapAndSpaceRun | Wide | yes |
| 26 | SideLongitudinalOneTwo | Wide | never |
| 27 | SideInnerlap | Wide | yes |
| 28 | SideRunMakeSpace | - | never |
| 29 | SpaceRunToCreateSpaceForOneTouchPass | Flexible | yes |
| 30 | MoveDownMakeSpaceSide | Flexible | yes |
| 31 | SideCrossRunning | Flexible | yes |
| 32 | DiagonalPostPlay | Flexible | never |
| 33 | ForeCheckPress | Frontline Pressure | yes |
| 34 | ForeCheckLineDown | Frontline Pressure | yes |
| 35 | ForeCheckLineUp | Frontline Pressure | yes |
| 36 | TransitionChase | Frontline Pressure | yes |
| 37 | RetreatBlockCreate | All-out Defence | yes |
| 38 | RetreatPressBack | All-out Defence | never |
| 39 | RetreatBlockForwardPass | All-out Defence | never |
| 40 | RetreatCrossBlockCreate | All-out Defence | never |
| 41 | NetDefenceInducementIntoTheCenter | Containment Middle | yes |
| 42 | NetDefenceCentralSurroundingPress | Containment Middle | never |
| 43 | PassCut | Containment Middle | never |
| 44 | SealOffInducementToTheSides | Containment Wide | yes |
| 45 | SealOffSideSurroundingPress | Containment Wide | yes |
| 46 | DoublePress | Aggressive | never |
| 47 | (empty) | | no |

## For the patch

All 48 are switched on. 21 of them are off in the stock game. Of these, 19 become possible by it; 20 and 47 are empty.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `subConcept[0..47]` | u32, switch | +0x10+0x4i | +0x8+0x4i | live | `140579840` | One switch for each of the 48 moves of the table; 14 of them do nothing. |
| `subConcept_passRequest_all_off` | bool, switch | +0x4 | +0xc8 | live | `140961860`, `140992EC0`, `1409AD830`, `1409B88D0` | See above. |
| `subConcept_passRequest_off` | bool, switch | +0x5 | +0xc9 | live | `140961860`, `140992EC0`, `1409AD830`, `1409B88D0` | See above. |

## Worth measuring

The stock switches against all on (passes that arrived, shots).
