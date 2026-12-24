# Test suite: half the lines, a quarter of the time, nothing dropped

Plan made by reading; "Carried out" at the end lists the finished groups with measured numbers. "Expected" columns are estimates, everything else is counted or read from ctest's cost files.

## Baseline

| | value | source |
|---|---|---|
| CPU seconds before sharing | 26,396 (2,529 tests) | cost file whose per-case entries predate `921f75593` ("play each match once per gate") |
| seconds after sharing and the faster tick (`a17e46bd7`, both already on this line) | 7,626 | Throughput's cost file, 23-12-26 20:51, its own branch |
| of those, entries above 20 s | 7,096 | same file |
| lines under `tests/` | 68,514 | all files, `wc -l` |
| of those, comment-only or blank | 13,372 | `^\s*(//\|$)` |

- The 26,396 s list is out of date: `MoveStepWire`, `PesForfeitMatch`, `PesPassTarget`, `PesHolder*` and `PesPressApproach` already run as grouped entries. The last three share one seed-7 match.
- The 7,626 s file has no time for `pes_restart_delay_test` (the entry that holds that shared match) and 73 entries that never ran there. The true total is higher. ctest's cost is wall time per entry, not CPU time, so the parallel diff entries (`--jobs`) are undercounted.
- **First step of the next sprint: one full timed run of this branch's own build, with user+sys per entry.** Every "before" below is replaced by it.

## Rule for each group

One commit. It lists every assertion before and after (case, macro, expression); both versions run green on the same build; seconds and lines before and after. A stop condition, seed, length or tolerance changes only if the assertion proves the same thing.

## Time, in order of gain

| # | group | before s | expected s | how |
|---|---|---|---|---|
| 1 | `pes_challenge_counters_test` + `pes_restart_taking_test` | 785 | 380 | Six matches (seeds 1000, 1001, 1002 for 2 min; 1000, 1001 for 3 min; 1001 for 1 min), all with default properties. Play the three 2-minute matches once in one executable and read the counters at their end. The mask-histogram case works on differences from a base, so any finished match serves it. Check first that seed 1000 still counts a slide at 2 min; otherwise keep its 3-minute match. |
| 2 | `pes_forfeit_test` | 958 | 650 | The two 2-minute full-time cases (red removed; yellow then red still on the pitch) play the same match up to their cards. Play it once to late in the second half, fork, and let each child book its man and play to the whistle. `ASideAtTheMinimumKeepsPlaying` keeps its 15 simulated minutes; the "one below the minimum" case can go on from it by a fifth red card, as the next stoppage ends it. |
| 3 | `pes_movestep_wire_test` | 606 | 250 | 46 cases, most of them on the same seed and length with 0 to 60 ticks. One match is built per configuration, then forked per case, so a case still changes only its own copy. The cases on the trace seed become probes on one run. The shootout case stays alone. |
| 4 | `pes_throwin_release_test` | 935 | 935 or less | Already four matches (seeds 2, 29, 28, 4) for all probes. Gain only if a probe set can stop once every probe has its evidence, and only for "at least one" assertions; the "never" assertions need the whole match. |
| 5 | `pes_hang_test`, `pes_stall_quick`, `pes_restart_delay_test` | 572 + 195 + unmeasured | to measure | Whole-match claims, each on its own key. Look for equal keys across the executables and move those probes into one. |
| 6 | `pes_goal_scene_hold_test` | 510 | 260 | Plays seed 3 to its first goal once per parameter. Fork at the goal per parameter; the loop-on and loop-off runs stay separate. |
| 7 | `sim_substitution_test`, `pes_stoppage_timing_test`, `pes_playerdb_wiring_test`, `pes_tick_a1_test`, `pes_period_end_test` | 758 | 350 | Same built match forked per case; whole-match readers as probes. |
| 8 | recorded diffs: core 587, translated drift 244, cutscene 170, presentation 70, pilot 35 | 1,106 | to measure | These depend on the content-keyed cache (`GF_DIFF_CACHE`): a cold run is the 26,396 s list's 2,004 / 1,594 / 1,331 / 1,000 / 707 s. One driver process over all spec sets loads the image once and links the layer once. Measure cold and warm separately. |

Fork is the snapshot: a match has no save/restore, and a copied process has the identical state, so a case sees the ticks it saw alone. Conditions: no second thread alive in the test process at the fork, and the child's gtest failures and skips must reach the parent. The helper goes into `pes_shared_match.hpp` with a check that a failing child fails the case.

`pes-gate-SeedShare2.md` limits groups 1, 4 and 5: merging the restart, throw-in, holder and press families cut their summed time by only 16.5 % and lengthened the longest entry by 21.5 %. So an executable takes in a file only where the two really play an equal key, and the longest entry is reported next to the sum. Its proof method is reused: each probe's stop frame and `GetDeterminismHash()` must be equal before and after.

## Lines (68,514 to about 37,000)

| group | lines now | cases / assertion lines | expected | how |
|---|---|---|---|---|
| `pes_movestep_{run,step,turn}_test`, `pes_movestep_test` | 10,220 | 413 / 1,160 | 5,000 | one shared host for the per-file fakes (`SyntheticHost`, `RowHost`'s derivatives, `RateHost`, `FakeHost`); rows of input and expected value, one loop per handler |
| `sim/pes_carrier_test` | 3,033 | 173 / 590 | 1,500 | table per decision function |
| `sim/pes_offball_test` | 1,727 | 82 / 314 | 900 | table per scorer |
| `pes_trap_oracle_test` | 1,524 | 17 / 112 | 800 | oracle rows into one table |
| match set-up in `tests/sim` | 26 files load the fixture database, 18 define their own `SharedRig` | | -1,000 | `pestest::SharedRig` and one `pestest::BuildMatch(MatchKey)` |
| the rest | about 52,000 | | about 29,800 | same patterns, longest file first |

The last row carries most of the reduction and has not been read file by file; 37,000 is the goal, not a finding. A table row keeps the case's name (`SCOPED_TRACE`), so a failure still names it. Comments that give an address or a source stay with their row.

## Carried out

### Group 1: challenge counters and restart taking

`pes_challenge_counters_test.cpp` is merged into `pes_restart_taking_test.cpp`: four matches for six (seeds 1000, 1001 and 1002 for two minutes, seed 1000 for three).

| | before | after |
|---|---:|---:|
| gtest seconds, same build and machine | 103.0 + 113.7 = 216.7 | 144.2 |
| lines | 160 + 126 = 286 | 206 |
| cases / assertions | 6 / 30 | 6 / 30 |

- The slide limit is `slides <= 200` on seed 1000's three-minute match, as before.
- The report and histogram cases read the 2-minute match of seed 1001 (before: 3 and 1 minutes). They assert "not negative" and differences from a base, which no length affects.

### Group 2: forfeit matches

`pes_forfeit_test.cpp`: six live matches become three. One is the old case with seven men for 900 simulated seconds. One goes from stoppage to stoppage (injury replaced, bench spent and injury left on, seven men, six men); one runs to full time with a card case on each side.

| | before | after |
|---|---:|---:|
| gtest seconds, same build and machine | 378.8 | 239.4 |
| lines | 356 | 340 |
| cases | 9 | 6 |

| old case | where its assertions are now |
|---|---|
| `ASideShortOfTheMinimumEndsTheMatchAtItsNextStoppage` | stoppage match, last step: all four; new: no restart is taken with six men |
| `ASideAtTheMinimumKeepsPlaying` | kept as it was; new: at least 35 restarts are seen in it |
| `AnInjuredPlayerIsReplacedWhileASubIsLeft` | stoppage match, first step |
| `AnInjuredPlayerStaysOnThePitchWhenTheBenchIsUsedUp` | stoppage match, second step, in the stoppage the first one reached |
| `ARedCardRemovesTheOffenderAndTheSideIsNotForfeited` | full-time match, AWAY: checked for four men sent off instead of one |
| `AYellowThenRedStillOnThePitchAtFullTimeForfeitsThreeNil` | full-time match, HOME, unchanged |

The two shared matches also watch seven men: HOME over one restart, AWAY over 16 in both halves.

### Group 3: move-step wire

`pes_movestep_wire_test.cpp`: 12 cases that only watch play read a recorded trace (one sample per man and tick) instead of each playing its match. Three matches are recorded for them: seed 1000 for 900 ticks, seed 7 for 3000 ticks with and without the ball put in play first. The other cases change the match they run, so they keep their own.

| | before | after |
|---|---:|---:|
| gtest seconds, same build and machine | 157.0 | 121.1 |
| lines | 1396 | 1352 |
| cases / assertions | 46 / 123 | 46 / 125 |

- All 123 assertions are kept. One reads the trace instead of the match (`CurrentMotionOf`, sampled after the same tick); the two added ones check the recording itself.
- `GetDeterminismHash()` equals the old run's at every old stop: seed 7 at 1800 and 3000 ticks, and at 1500 and 3000 with the ball in play first.
- Every number the cases print is the same as before (issues, same-clip ticks, state ticks, metres moved, 256 turns with median 0.613315284).
- `TheFacingWordIsTheRootYawNotTheTravelDirection` keeps its own match: `TickRequest` advances the man's stored displacement, so it changes what it watches.
- Most of the remaining time is the shoot-out, a match of its own.

### Group 4: request words as lists

`pes_movestep_{run,step,turn}_test.cpp` and `pes_movestep_test.cpp` set about 2,000 request words, one per line. They are now lists (`Set(req, {U(kKind, 2), F(kFacing, 10.0f)})`, `tests/pes_movestep_request.hpp`), which call the same `SetU`, `SetF` and `SetByte` in the same order. The run tests' host with its two synthetic tables is one helper.

| | before | after |
|---|---:|---:|
| lines, helper header included | 10,220 | 8,871 |
| cases (run, step, turn, base) | 114 + 87 + 86 + 126 | the same names |
| assertion statements | 326 + 202 + 262 + 372 | the same text, but one that uses two renamed local constants |

Old and new pass on the same build; the four run in under a second, so there is no time to gain.

### Group 5: field assignments as initialisers

In 70 files, a declaration followed by one assignment per field is now one designated initialiser (`T in{.a = 1, .b = 2};`). Fields that were left unset are now zero or their default for certain.

| | before | after |
|---|---:|---:|
| lines of the 70 files | 38,017 | 36,485 |
| lines under `tests/` | 67,002 | 65,470 |
| cases / assertion statements | 1,739 / 6,560 | the same text |

Old and new were run on the same build: all 70 programs give the same result for every case. Files whose run plays whole matches were left out, as they could not be compared in the time.

Three cases were red in old and new alike and are green since: the wide goal scene, the ball actions' ids, the staged throw-in walk.

### Group 6: carrier tables

`sim/pes_carrier_test.cpp`: the cases that change one thing in a passing situation and look at one answer are rows of a table (what it is, what it changes, the answer). The five units' fixtures share one set-up. A row that was a test of its own keeps the test's name in its label or in the comment above it.

| | before | after |
|---|---:|---:|
| lines | 2,812 | 2,165 |
| tests | 173 | 103 |
| assertions evaluated in a run | 1,159 | 1,079 |

The 80 fewer are the two checks of the shared set-up (the install opens, its constants load) in 40 fixture tests that no longer run on their own. Counted with an instrumented copy of both versions; a row starts from the situation itself, not from what the row before left.

### Group 7: move-step hosts and requests

A request is declared with its words (`MoveReq req = Request({...})`, or `Filled({...})` over the turn tests' common words), and a host with the clip it plays (`HostOn(0x1000, 2000)`, `ArmHHost()`, `LockHost(...)`).

| | run | step | turn | base |
|---|---:|---:|---:|---:|
| lines before | 2,487 | 1,982 | 2,065 | 1,994 |
| lines after | 2,408 | 1,922 | 1,951 | 1,983 |
| tests | 114 | 90 | 86 | 126 |
| assertions evaluated, before and after | 695 | 262 | 408 | 1,062 |

### Group 8: opening the install

51 files open the user's install with `REQUIRE_INSTALL_EXE`, `REQUIRE_INSTALL_VFS` or `REQUIRE_INSTALL` (`tests/pes_install.hpp`) instead of five to eight lines of their own. The checks are the same: skip without an install (with the file's own message), fail with the loader's message when the exe or the archives do not open. The exe is opened once per program. Lines under `tests/`: 64,618 -> 64,215. All 51 programs were run: 1,356 cases pass, 2 skip as they did before, none fails.

### Group 9: the match's constants, rig and database

17 match test files each had their own loaders for the rig (17), the fixture database (7) and the constants (31 in four files). They use `pes_match_constants.hpp`, which loads the same things once per program. Lines under `tests/`: 64,215 -> 63,414. All 17 programs were run: the same number of tests as before, all green, none skipped.

### Group 10: off-ball scenes

`sim/pes_offball_test.cpp`: the staged scenes (`Candidate`, `PassToMate`, `CrowdedSB`, `SecondLineForward`) are built once each instead of in every case, `Stops` reads the stop test on fresh nearest rows, and the 13 `OffBallStyleRunDepth` cases are one table of 29 rows, each named after its case. 1,702 -> 1,490 lines, 81 -> 69 tests, 407 assertions evaluated before and after.

### Group 11: shared requests in the step and run files

The words most cases of a suite share are in one request (`StepLoopRequest`, `RunToStepRequest`, `StepLoopChangeRequest`, `EnterAccelerateRequest`); a case lists its own. Step 1,922 -> 1,889 lines, run 2,401 -> 2,396; 262 and 693 assertions evaluated before and after.

### Group 12: the locomotion ladder, the ramp and the target fill

`pes_movestep_test.cpp`: the 21 `LocomotionStyle` cases are one table, so are the 12 `AccelerationRamp` cases; each row is named after its case and starts from a fresh host. `MoveFill` cases take their request from `Fill(command)`. 1,936 -> 1,726 lines, 126 -> 95 tests, 1,050 assertions evaluated before and after.

### Group 13: a file's constants stand once

28 files built the same constants (or the same pitch, or rows) at the top of each case, 4 to 32 times a file; they stand once at file scope now. A `BallState` is written as one initialiser. Lines under `tests/`: 62,972 -> 62,593. The 810 tests and 3,080 assertions of these files are the same text as before; all were run, and only `PesAnimeAction.ABallActionIsNeverTakenForMovementOrForTheTrapItself` is red (below).

### Group 14: one fixture match, one host per clip

Six match test files built the same match (the fixture teams, seed 1000, five minutes) with their own function and macro; they use `tests/sim/pes_fixture_match.hpp`. The goal anchor's 14 exe openings are `REQUIRE_EXE()`, and the turn and run files take a host already on its clip (`HostOn`, `StandingOn`). Lines under `tests/`: 62,593 -> 62,312. Old and new evaluate the same number of assertions (run 693, turn 407, goal anchor 692); the match files run the same cases, all green, and the move-step wire prints the same counts as before.

### Group 15: more case tables

One table instead of single cases for the possession latch, the tackle's readiness bits, the time-up judge, the press orders, the keeper's carry, step and depth, the fold's picks; one macro each for the clock, the tackle, dodge and event-routing tables. Builders return their value directly, and bare `// ----` rules are gone. Lines under `tests/`: 62,312 -> 61,468.

| file | assertions evaluated before | after |
|---|---:|---:|
| possession 62, tackle 327, clock 1,245, dodge 246, events 501, press world 996, team tick 140 | same | same |
| keeper | 128 | 124: four rows with the same input and the same assertion stand once |
| mentality | 214 | 204: the install's two checks, in five cases that no longer run on their own |

All 47 changed files were built and run; only the `PesAnimeAction` case below is red.

## The red list

Suite run of 24-12-26 on `cd5a148dc` (sprint 10), `ctest -j4`. Phase 1: 2,191 entries, one red. The 11 entries of phase 2 and 15 of the 16 long ones: green. **Not finished: `pes_restart_delay_test` without the quick case**, stopped after 21 minutes; it holds the other ten reds. The column says where each was last seen red.

| red case | last seen | cause | what it would take |
|---|---|---|---|
| `PesAnimeAction.ABallActionIsNeverTakenForMovementOrForTheTrapItself` | this run | A body in a ball action reads as MOVE; the ids themselves turned six match cases red (next section) | PES's own frame driving the body |
| `PesRestartDelay.AThrowInIsReleasedFromItsSpotAndTaken`, `.AThrowInIsCarriedToItsSpotAndReleasedThere` | sprint 9, current code | The carrying taker is moved to the ceremony stand at the lift's end (end of this file) | Set only his depth, then solve the stall this uncovers on seed 7 |
| `PesRestartDelay.AWhistleLeavesTheBallInFlight` | sprint 8, with the action ids | One stop's ball goes from 9.0 m/s to 0 on the whistle's tick. Which code stops it is not known | Trace that stop (seed 7, 785,166 ms) |
| `PesStall.AGrantedRestingTouchStartsPesDribble`, `.AGrantedRestingTouchReachesPesDribble` | sprint 8, with the action ids | 11 of 33 men granted a touch on a resting ball leave the dribble without being the holder. Root cause not known | PES's trap end, holder and dribble tick in one frame |
| `PesPressApproach.ALoosePresserCommandNamesTheActionPressTarget`, `.ADesignatedManWithNoHolderIsCommandedToTheRestingBall` | sprint 8, with the action ids | The man's decision is one tick old when he becomes the presser: PES runs ActionPress every frame, GF thinks before the holder changes (`pes-port-PressLane4.md` 2) | PES's per-frame ActionPress; the re-think patch fails the stall limits (`pes-port-PressLane5.md`) |
| `PesPassTarget.EveryPassGetEpisodeIsWithinPesLiveRange` | sprint 8, with the action ids | Most of the time over the bound is receivers at the ball in TRAP without a touch (day log 23-11-26, PassLane1) | PES's contact and reach gate for the trap |
| `PesPassTarget.ThePassGetAimIsTheBallWhileTheBallRests` | sprint 8, with the action ids | GF writes only sample 0 of the ball prediction (B+0x88 + 0x28*j), so the aim stands metres off the ball (same log) | Fill every prediction sample |
| `PesPassTarget.ATrapsRootMovesByExactlyTheStrikeAdjusterStep` | sprint 8, with the action ids | The clip's own root track is added to the strike adjuster's step (`pes-port-WalkLane1.md` 3) | Replace the root while the strike flag is set, as PES does |

## The action ids of a kicking body: taken out again

`4cd1f2db4` gave a GF body in a pass, shot, slide, tackle or keeper clip PES's own action id instead of MOVE. It turned `PesAnimeAction.ABallActionIsNeverTakenForMovementOrForTheTrapItself` green and six match cases red. Proof: the same tree (`7f91a9fb4`) built once with and once without that change of `src/sim/onthepitch/pestrapactor.cpp`.

| case | with the ids | without |
|---|---|---|
| `PesForfeitMatch.ASideAtTheMinimumKeepsPlaying` | red: 34 restarts, needs 35 | green |
| `PesHolderLatch.ALastToucherWithLivePossessionBecomesTheHolder` | red | green |
| `PesStall.AHolderIsNeverHandedANewTrap` | red | green |
| `PesStall.NoPesTrapStartIsRefusedByTheBody` | red | green |
| `PesStall.ALiveBallNeverLiesStillLongEnoughForTheBreaker` | red: 4,965 forced ticks, limit 2,229 | green |
| `PesStall.APesDribblerGoesToABallAtRestOrLeavesTheDribble` | red | green |

So the body reads as MOVE again, and `PesAnimeAction.ABallActionIsNeverTakenForMovementOrForTheTrapItself` is red again: it asks for exactly those ids (six functions, all answered MOVE). `PesStallQuick` is back at 53 forced ticks (limit 53).

## Times of groups not yet changed

Unchanged tests on this build, gtest seconds.

| entry | s |
|---|---:|
| `pes_goal_scene_hold_test` | 156.6 (PES loop 102.8, switch off 25.7, no scene 28.0) |
| `pes_hang_test` | 152.5 (one match) |
| `pes_restart_delay_test` | over 700 (stopped there); its first case 39, the second with the PES loop 183, the third 55 |
| `sim_substitution_test` | 45.0 (celebration case 36.4) |
| `pes_stoppage_timing_test` | 34.3 (one match) |

Still red: `PesRestartDelay.AThrowInIsReleasedFromItsSpotAndTaken` and `AThrowInIsCarriedToItsSpotAndReleasedThere`. Cause: since `810de3b5a` a taker who carried the ball is moved to the ceremony taker's stand when the lift ends, 0.75 m from his carry spot (limit 0.65 m), because the stand has the restart point's x. PES's own carrying takers stand up to 2 m along the line from it (`pes-re-throwin-choreography.md` 3.3). Keeping his x and setting only the depth turns both green (and `pes_throwin_release_test` stays 9/9), but the seed-7 match then runs differently and `PesStallQuick` counts 2,540 forced ticks on a resting live ball (limit 53). The change is not in until that stall is understood.

Recorded diffs with the shared cache (`GF_DIFF_CACHE`) filled, ctest wall seconds: pilot 12.9 (245 cached answers), presentation 11.7 (546), cutscene 14.4 (687), core 118.7 (2,509, 27 objects compiled), translated drift 84.4. The 700 to 2,000 s of the first list are cold runs; no cold run was timed here.
