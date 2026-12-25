# tutorialNone.o (constant_tutorial.bin)

**What it governs.** The training exercises: who stands where, how the ball comes into play, what ends an attempt, how many points give a medal. This page stands for all 28 tables of `constant_tutorial.bin` and `constant_tutorialConsole.bin`,
one for each exercise, all with the same fields. We found no way from here into an ordinary match: every reader asks for the exercise that runs.

**The strongest knobs**

1. `gradeBronze`, `gradeSilver`, `gradeGold`: points for the medals.
2. `isLineOutEnd`, `isFoulEnd`, `isOppGoalEnd`, `isPylonEnd`, `isTimeoutEnd`: which mistakes end the attempt.
3. `looseBallTime`, `looseBallLimitSpeed`, `looseBallLimitDistance`: how soon a lost ball counts as a failure.
4. `playersAction`: overrides the thinking of all players.
5. `playerData[]`: who takes part and where he starts.

**Traps**

- `intValue01` to `10` and `floatValue01` to `10` mean something else in each exercise; more than fifty functions, one group for each exercise, pick theirs out of the block (`140A61B70`).
- The two start players are easy to mix up: `startPlayerNo` is the man **the user steers**, `startBallPlayerNo` the man who has the ball first.
- For a penalty kick `startBallPlayerNo` and `startPlayerNo` are ignored: the exe puts in the team's own penalty taker (`1408C5080`).
- `nowConeCount` above 60 and `nowPanelCount` above 9 are cut to that.
- There are text fields too (kind of restart, level of the two teams, kind of cone and object). They take the names listed below and nothing else.

The column "read by" is empty for this object: the number of the table is a variable here, so the search cannot tie the reads to it. They were read by hand in `14048DDF0`.

## From the table to the exercise, `14048DDF0`

The exercise's number lies at +0x360 of the running exercise. The function takes that table and copies it, once at the start, into the training record that everything else asks:

```
end conditions and waits   -> 140A61B60      players 0..39     -> number, place, direction
intValue, floatValue       -> 140A61B70      cones 0..59       -> place, radius, kind
medals                     -> 140A61AB0      panels 0..8       -> place and size on the goal
                                             objects 0..15     -> place, direction, kind, "is a target"
```

In words: everything on this page is read when the exercise begins; the match engine sees only what this function made of it.

### When is an attempt over, `14048FE40`, `14048BE60`, `14048E6D0`

```
event 4                                        and isLineOutEnd
event 3 of the referee's record, wrong side    and isOppGoalEnd
event 5, and one team has had the ball since   and isFoulEnd
a flag that one exercise sets (`1404C0FC0`)     and isPylonEnd
the time is up                                 and isTimeoutEnd
the ball has been loose for more than looseBallTime          (0: never)
the other team has had the ball for more than takingBallTime (0: never)

"loose":  the ball is slower than looseBallLimitSpeed  and  no player is within looseBallLimitDistance of it
```

The events are set in `140454570`. That 3, 4 and 5 are goal, ball out and foul, and that the flag is a fallen cone, is what the names of the switches say; it was not proven.

All times count the steps of the attempt and are turned into milliseconds (`1404901D0`).

In words: a ball that lies about counts as lost only if it is slow **and** nobody is near it. A higher speed limit or a smaller distance ends attempts sooner.

### Medals, `140A61AB0`

`points >= gradeGold` gold, else `>= gradeSilver` silver, else `>= gradeBronze` bronze, else none. Asked in this order, so a silver limit above the gold one is never given.

### `playersAction`, `1406295A0`

0: the players think for themselves. 1, 2, 3, 4: every player the computer steers gets action 0x38, 0x32, 0x34 or 0x33 of his action list at once, before any thinking.

### The words of the text fields

`TUTORIAL_RESTART_KIND_` NORMAL, THROW_IN, GOAL_KICK, CORNER_KICK, FREE_KICK, PENALTY_KICK (`140A60F10`); `MATCH_LEVEL_` BEGINNER, AMATEUR, REGULAR, PROFESSIONAL, TOPPLAYER, SUPERSTAR (`140A610D0`, level = 100 times the place in this list);
`TUTORIAL_CONE_KIND_` NORMAL, DASH (`140A609B0`); `TUTORIAL_OBJECT_KIND_` DUMMY, SMALL_GOAL, RUN_MARKER, START_AREA_POINT, END_AREA_POINT, CONE_GATE_POINT, DUMMY_BRIDGE_X3 to X5, DUMMY_RACK_X3 to X5 (`140A60BA0`).

## Fields

@fields
gradeBronze | live | points | (!) Least points for bronze.
gradeSilver | live | points | (!) Least points for silver.
gradeGold | live | points | (!) Least points for gold.
limitiTime | live | ms | (!) Time allowed for the exercise; the running clock is set from it (`140A61880`, `140A44040`). 0: no limit.
isTimeoutEnd | live | switch | (!) On: the attempt ends when the time is up.
isLineOutEnd | live | switch | (!) On: it ends when the ball goes out.
isOppGoalEnd | live | switch | (!) On: it ends when the other team scores.
isFoulEnd | live | switch | (!) On: it ends with a foul after which the other team has the ball.
isPylonEnd | live | switch | (!) On: it ends when a cone falls.
isContinuousTimer | live | switch | (!) On: the clock runs on over several attempts instead of starting anew.
isCursorFix | live | switch | (!) On: the user keeps the man he starts with, the cursor never changes (`140A56000`).
isSetBallMode | live | switch | (!) Off: the exe adjusts the ball's start for men who are not the first on the ball (`140922590`).
looseBallTime | live | ms | (!) How long a ball may be loose. 0: for ever.
looseBallLimitSpeed | live | km/h | (!) Slower than this it may count as loose.
looseBallLimitDistance | live | m | (!) And with nobody nearer than this.
takingBallTime | live | ms | (!) How long the other team may have the ball. 0: for ever.
successWaitTime | live | not known | (!) Pause after a success.
successDemoTime | live | not known | (!) Length of the scene after a success.
failureWaitTime | live | not known | (!) Pause after a failure.
failureDemoTime | live | not known | (!) Length of the scene after a failure.
maxContinueCount | live | number | (!) Attempts in a row; the display counts them down (`1420F9360`).
setupCount | live | number | (!) How many different set-ups the exercise goes through, one after the other (`1404911E0`).
startPlayerNo | live | player | (!) The man the user steers. 0 to 10 one team, 11 to 21 the other.
startBallPlayerNo | live | player | (!) The man who has the ball at the start.
startPlayerBallOffset | live | m | (!) How far in front of him the ball lies.
runningPlayerNo | live | player | (!) The man an exercise with run markers sends off (`14048F0D0`).
playersAction | live | 0 to 4 | (!) See above.
playerData[].playerNo | live | player | (!) Who. -1: the place is free.
playerData[].setupNo | live | number | (!) In which set-up he takes part.
playerData[].startPos* | live | m | (!) Where he starts, x and z on the pitch.
playerData[].startRot | live | degrees | (!) Which way he looks.
nowConeCount | live | number | (!) Cones on the pitch, at most 60.
coneData[].pos* | live | m | (!) Where the cone stands.
coneData[].radius | live | m | (!) Its radius: one exercise sets the second point two radii beside the first (`1404A0B90`).
nowPanelCount | live | number | (!) Target panels in the goal, at most 9.
panelType | live | number | (!) Kind of the panels.
panelData[].* | live | m | (!) Place and size of the panel.
objectData[].isTarget | live | switch | (!) On: it counts as a target.
objectData[].pos* | live | m | (!) Where it stands.
objectData[].rotation | live | degrees | (!) Which way it faces.
intValue* | live | | (!) Depends on the exercise.
floatValue* | live | | (!) Depends on the exercise.
@end
