# The dt18 atlas

What every value of `common/match/constant/*.bin` (`Data/dt18_all.cpk`, and whatever an installed patch lays over it) does in
the match: who reads it, what is computed with it, what raising and lowering it changes, and where a number in the exe
overrules it. Made for people who tune these tables.

Values are not listed here. `python3 tools/dt18_atlas.py` reads them from your own install and prints each field with the stock
value, the installed value and the line from these pages.

## Progress

1968 fields in all (families counted once); 1968 explained on 86 pages: 917 live, 161 read without effect, 890 without a reader; **0 not explained yet**.

Lists count as one field (`normalShootGageMax[0..5]`). "With a reader" is the result of the search alone (see below). A field counts as explained only when the calculation at its
readers has been read; an object without a page is not explained, whatever the search found.

### constant_match.bin

| object | fields | with a reader | live | no effect | no reader | not explained yet | page | older docs |
|---|---|---|---|---|---|---|---|---|
| animeAgingDribble | 11 | 0 | 0 | 0 | 11 | 0 | [animeAgingDribble](animeAgingDribble.md) | [injury-fatigue](../re/pes-re-injury-fatigue.md) |
| animeAgingFreeMove | 6 | 0 | 0 | 0 | 6 | 0 | [animeAgingFreeMove](animeAgingFreeMove.md) | [injury-fatigue](../re/pes-re-injury-fatigue.md) |
| animeAgingKick | 6 | 0 | 0 | 0 | 6 | 0 | [animeAgingKick](animeAgingKick.md) | [injury-fatigue](../re/pes-re-injury-fatigue.md) |
| animeAgingTrap | 14 | 0 | 0 | 0 | 14 | 0 | [animeAgingTrap](animeAgingTrap.md) | [injury-fatigue](../re/pes-re-injury-fatigue.md) |
| ball | 66 (186 values) | 55 | 55 | 0 | 11 | 0 | [ball](ball.md) | [ball-constants](../re/pes-re-ball-constants.md), [ball-contact-2](../re/pes-re-ball-contact-2.md), [ball-contact](../re/pes-re-ball-contact.md), [defender-decisions-port](../re/pes-re-defender-decisions-port.md) |
| cameraInplay | 60 | 23 | 23 | 0 | 37 | 0 | [cameraInplay](cameraInplay.md) | [ball-constants](../re/pes-re-ball-constants.md), [camera-settings](../re/pes-re-camera-settings.md), [camera-target](../re/pes-re-camera-target.md), [officials-ball](../re/pes-re-officials-ball.md) |
| cameraSetplay | 9 | 9 | 9 | 0 | 0 | 0 | [cameraSetplay](cameraSetplay.md) | [setpiece-referee](../re/pes-re-setpiece-referee.md), [stadium-camera](../re/pes-re-stadium-camera.md) |
| command | 7 | 4 | 4 | 0 | 3 | 0 | [command](command.md) | [hud-ui](../re/pes-re-hud-ui.md), [injury-fatigue](../re/pes-re-injury-fatigue.md) |
| cpuLevel | 8 (272 values) | 0 | 0 | 0 | 8 | 0 | [cpuLevel](cpuLevel.md) | [hud-ui](../re/pes-re-hud-ui.md) |
| cursor | 4 | 0 | 0 | 0 | 4 | 0 | [cursor](cursor.md) | [hud-ui](../re/pes-re-hud-ui.md), [injury-fatigue](../re/pes-re-injury-fatigue.md) |
| feintCommand | 10 (1332 values) | 8 | 8 | 0 | 2 | 0 | [feintCommand](feintCommand.md) | [hud-ui](../re/pes-re-hud-ui.md) |
| injury | 11 | 0 | 0 | 0 | 11 | 0 | [injury](injury.md) | [ball-constants](../re/pes-re-ball-constants.md), [hud-ui](../re/pes-re-hud-ui.md), [injury-fatigue](../re/pes-re-injury-fatigue.md), [leftovers-2](../re/pes-re-leftovers-2.md) |
| inplayDemo | 7 | 6 | 6 | 0 | 1 | 0 | [inplayDemo](inplayDemo.md) | [hud-ui](../re/pes-re-hud-ui.md), [injury-fatigue](../re/pes-re-injury-fatigue.md) |
| mlScreenShot | 19 (323 values) | 19 | 19 | 0 | 0 | 0 | [mlScreenShot](mlScreenShot.md) | [hud-ui](../re/pes-re-hud-ui.md) |
| modeMatchup | 9 (51 values) | 9 | 9 | 0 | 0 | 0 | [modeMatchup](modeMatchup.md) | [hud-ui](../re/pes-re-hud-ui.md) |
| pes15Test | 18 | 14 | 14 | 0 | 4 | 0 | [pes15Test](pes15Test.md) | [defender-decisions](../re/pes-re-defender-decisions.md), [duels-fouls](../re/pes-re-duels-fouls.md), [hud-ui](../re/pes-re-hud-ui.md), [injury-fatigue](../re/pes-re-injury-fatigue.md) |
| pesSmart | 93 | 0 | 0 | 0 | 93 | 0 | [pesSmart](pesSmart.md) | [hud-ui](../re/pes-re-hud-ui.md), [injury-fatigue](../re/pes-re-injury-fatigue.md), [locomotion](../re/pes-re-locomotion.md), [matchlogic](../re/pes-re-matchlogic.md) |
| rating | 39 (129 values) | 27 | 27 | 0 | 12 | 0 | [rating](rating.md) | [hud-ui](../re/pes-re-hud-ui.md) |
| setplayGuideCommon | 6 | 4 | 2 | 2 | 2 | 0 | [setplayGuideCommon](setplayGuideCommon.md) | [setpiece-referee](../re/pes-re-setpiece-referee.md) |
| setplayGuideCornerKick | 23 | 23 | 1 | 22 | 0 | 0 | [setplayGuideCornerKick](setplayGuideCornerKick.md) | [setpiece-referee](../re/pes-re-setpiece-referee.md) |
| setplayGuideFreeKickFar | 24 | 24 | 1 | 23 | 0 | 0 | [setplayGuideFreeKickFar](setplayGuideFreeKickFar.md) |  |
| setplayGuideFreeKickMiddle | 24 | 24 | 1 | 23 | 0 | 0 | [setplayGuideFreeKickMiddle](setplayGuideFreeKickMiddle.md) |  |
| setplayGuideFreeKickNear | 24 | 24 | 1 | 23 | 0 | 0 | [setplayGuideFreeKickNear](setplayGuideFreeKickNear.md) |  |
| setplayGuideGoalKick | 23 | 23 | 1 | 22 | 0 | 0 | [setplayGuideGoalKick](setplayGuideGoalKick.md) | [setpiece-referee](../re/pes-re-setpiece-referee.md) |
| teamEmotion | 8 (28 values) | 0 | 0 | 0 | 8 | 0 | [teamEmotion](teamEmotion.md) | [hud-ui](../re/pes-re-hud-ui.md), [injury-fatigue](../re/pes-re-injury-fatigue.md), [matchlogic](../re/pes-re-matchlogic.md) |
| throwin | 18 | 18 | 18 | 0 | 0 | 0 | [throwin](throwin.md) | [hud-ui](../re/pes-re-hud-ui.md), [locomotion](../re/pes-re-locomotion.md), [setpiece-referee](../re/pes-re-setpiece-referee.md), [throwin-choreography](../re/pes-re-throwin-choreography.md) |
| userPlayTendencyTest | 21 | 0 | 0 | 0 | 21 | 0 | [userPlayTendencyTest](userPlayTendencyTest.md) | [hud-ui](../re/pes-re-hud-ui.md) |

### constant_player.bin

| object | fields | with a reader | live | no effect | no reader | not explained yet | page | older docs |
|---|---|---|---|---|---|---|---|---|
| avoid | 18 | 8 | 8 | 0 | 10 | 0 | [avoid](avoid.md) | [matchlogic](../re/pes-re-matchlogic.md), [trap-inputs](../re/pes-re-trap-inputs.md) |
| ballplayer | 23 (18772 values) | 4 | 4 | 0 | 19 | 0 | [ballplayer](ballplayer.md) |  |
| ballplayerAnalyze | 1 | 0 | 0 | 0 | 1 | 0 | [ballplayerAnalyze](ballplayerAnalyze.md) |  |
| ballplayerClear | 1 | 0 | 0 | 0 | 1 | 0 | [ballplayerClear](ballplayerClear.md) |  |
| ballplayerDebug | 4 (110 values) | 0 | 0 | 0 | 4 | 0 | [ballplayerDebug](ballplayerDebug.md) | [trap-inputs](../re/pes-re-trap-inputs.md) |
| ballplayerDribble | 1 | 0 | 0 | 0 | 1 | 0 | [ballplayerDribble](ballplayerDribble.md) |  |
| ballplayerFeint | 1 | 0 | 0 | 0 | 1 | 0 | [ballplayerFeint](ballplayerFeint.md) |  |
| ballplayerGk | 14 | 0 | 0 | 0 | 14 | 0 | [ballplayerGk](ballplayerGk.md) | [injury-fatigue](../re/pes-re-injury-fatigue.md), [setpiece-referee](../re/pes-re-setpiece-referee.md) |
| ballplayerPass | 1 | 0 | 0 | 0 | 1 | 0 | [ballplayerPass](ballplayerPass.md) |  |
| ballplayerPlayImage | 1 | 0 | 0 | 0 | 1 | 0 | [ballplayerPlayImage](ballplayerPlayImage.md) | [contact-2](../re/pes-re-contact-2.md) |
| ballplayerSetplay | 9 | 6 | 6 | 0 | 3 | 0 | [ballplayerSetplay](ballplayerSetplay.md) | [setpiece-choreography](../re/pes-re-setpiece-choreography.md), [setpiece-kicker](../re/pes-re-setpiece-kicker.md), [setpiece-referee](../re/pes-re-setpiece-referee.md), [taker-release](../re/pes-re-taker-release.md) |
| ballplayerShoot | 1 | 0 | 0 | 0 | 1 | 0 | [ballplayerShoot](ballplayerShoot.md) | [header-contact-live](../re/pes-re-header-contact-live.md) |
| block | 12 | 12 | 12 | 0 | 0 | 0 | [block](block.md) | [defender-decisions-port](../re/pes-re-defender-decisions-port.md), [defender-decisions](../re/pes-re-defender-decisions.md), [injury-fatigue](../re/pes-re-injury-fatigue.md) |
| centering | 28 (40 values) | 13 | 12 | 1 | 15 | 0 | [centering](centering.md) |  |
| contact | 18 | 18 | 18 | 0 | 0 | 0 | [contact](contact.md) | [pes-ai-map](../re/pes-ai-map.md), [contact-2](../re/pes-re-contact-2.md), [contact](../re/pes-re-contact.md), [duels-fouls](../re/pes-re-duels-fouls.md) |
| dribble | 25 | 19 | 19 | 0 | 6 | 0 | [dribble](dribble.md) | [injury-fatigue](../re/pes-re-injury-fatigue.md) |
| feint | 4 | 2 | 2 | 0 | 2 | 0 | [feint](feint.md) | [contact-2](../re/pes-re-contact-2.md), [injury-fatigue](../re/pes-re-injury-fatigue.md) |
| flypass | 37 (52 values) | 34 | 34 | 0 | 3 | 0 | [flypass](flypass.md) |  |
| freekick | 3 | 0 | 0 | 0 | 3 | 0 | [freekick](freekick.md) | [cutscene-roles](../re/pes-re-cutscene-roles.md), [foul-choreography](../re/pes-re-foul-choreography.md), [setpiece-referee](../re/pes-re-setpiece-referee.md) |
| freemove | 14 | 11 | 8 | 3 | 3 | 0 | [freemove](freemove.md) | [a3helpers](../re/pes-re-a3helpers.md), [movestep-wave1](../re/pes-re-movestep-wave1.md) |
| gk | 29 | 23 | 22 | 1 | 6 | 0 | [gk](gk.md) | [injury-fatigue](../re/pes-re-injury-fatigue.md), [keeper-port](../re/pes-re-keeper-port.md) |
| goalKick | 8 | 8 | 8 | 0 | 0 | 0 | [goalKick](goalKick.md) | [setpiece-choreography](../re/pes-re-setpiece-choreography.md), [setpiece-referee](../re/pes-re-setpiece-referee.md) |
| grounderpass | 35 (46 values) | 28 | 28 | 0 | 7 | 0 | [grounderpass](grounderpass.md) |  |
| matchup | 12 | 0 | 0 | 0 | 12 | 0 | [matchup](matchup.md) | [header-contact-live](../re/pes-re-header-contact-live.md), [injury-fatigue](../re/pes-re-injury-fatigue.md) |
| motivation | 2 | 0 | 0 | 0 | 2 | 0 | [motivation](motivation.md) | [header-contact-live](../re/pes-re-header-contact-live.md), [injury-fatigue](../re/pes-re-injury-fatigue.md), [matchlogic](../re/pes-re-matchlogic.md) |
| moveOnPass | 5 | 2 | 2 | 0 | 3 | 0 | [moveOnPass](moveOnPass.md) |  |
| passget | 43 | 19 | 14 | 5 | 24 | 0 | [passget](passget.md) |  |
| penaltykick | 13 | 13 | 13 | 0 | 0 | 0 | [penaltykick](penaltykick.md) | [setpiece-choreography](../re/pes-re-setpiece-choreography.md), [setpiece-referee](../re/pes-re-setpiece-referee.md) |
| playStyle | 1 (462 values) | 0 | 0 | 0 | 1 | 0 | [playStyle](playStyle.md) | [playing-styles](../re/pes-re-playing-styles.md), [style-census](../re/pes-re-style-census.md) |
| press | 1 | 0 | 0 | 0 | 1 | 0 | [press](press.md) | [injury-fatigue](../re/pes-re-injury-fatigue.md) |
| reaction | 1 | 1 | 1 | 0 | 0 | 0 | [reaction](reaction.md) | [injury-fatigue](../re/pes-re-injury-fatigue.md) |
| shoot | 22 (52 values) | 20 | 20 | 0 | 2 | 0 | [shoot](shoot.md) | [header-contact-live](../re/pes-re-header-contact-live.md), [matchlogic](../re/pes-re-matchlogic.md) |
| sliding | 5 | 3 | 3 | 0 | 2 | 0 | [sliding](sliding.md) | [defender-decisions-port](../re/pes-re-defender-decisions-port.md), [defender-decisions](../re/pes-re-defender-decisions.md), [duels-fouls](../re/pes-re-duels-fouls.md), [injury-fatigue](../re/pes-re-injury-fatigue.md) |
| tackle | 40 | 27 | 27 | 0 | 13 | 0 | [tackle](tackle.md) | [pes-ai-map](../re/pes-ai-map.md), [defender-decisions-port](../re/pes-re-defender-decisions-port.md), [defender-decisions](../re/pes-re-defender-decisions.md), [duels-fouls](../re/pes-re-duels-fouls.md) |
| throughpass | 97 (118 values) | 27 | 27 | 0 | 70 | 0 | [throughpass](throughpass.md) |  |
| trap | 120 | 96 | 80 | 16 | 24 | 0 | [trap](trap.md) | [pes-ai-map](../re/pes-ai-map.md), [foundation-areas](../re/pes-re-foundation-areas.md), [header-contact-live](../re/pes-re-header-contact-live.md), [matchlogic](../re/pes-re-matchlogic.md) |

### constant_positionCK.bin

| object | fields | with a reader | live | no effect | no reader | not explained yet | page | older docs |
|---|---|---|---|---|---|---|---|---|
| positionCK, positionCK_4_1 .. _6_3 (10 objects) | 4 (88 values) | 0 | 4 | 0 | 0 | 0 | [positionCK](positionCK.md) | [setpiece-choreography](../re/pes-re-setpiece-choreography.md), [setpiece-referee](../re/pes-re-setpiece-referee.md) |

### constant_positionPK.bin

| object | fields | with a reader | live | no effect | no reader | not explained yet | page | older docs |
|---|---|---|---|---|---|---|---|---|
| positionNone, positionPK_2 .. _5 (5 objects) | 4 (88 values) | 0 | 4 | 0 | 0 | 0 | [positionNone](positionNone.md) | [setpiece-referee](../re/pes-re-setpiece-referee.md) |

### constant_shootAging.bin

| object | fields | with a reader | live | no effect | no reader | not explained yet | page | older docs |
|---|---|---|---|---|---|---|---|---|
| blockDebug, blockDebug01 .. 20 (21 objects) | 41 | 0 | 0 | 0 | 41 | 0 | [blockDebug](blockDebug.md) |  |

### constant_stadium.bin

| object | fields | with a reader | live | no effect | no reader | not explained yet | page | older docs |
|---|---|---|---|---|---|---|---|---|
| demoarea_* (83 objects) | 28 (83 values) | 26 | 26 | 0 | 2 | 0 | [demoarea_st000](demoarea_st000.md) |  |
| studiumPositionData | 28 (83 values) | 0 | 0 | 0 | 28 | 0 | [studiumPositionData](studiumPositionData.md) | [setpiece-referee](../re/pes-re-setpiece-referee.md), [stadium-camera](../re/pes-re-stadium-camera.md) |

### constant_team.bin

| object | fields | with a reader | live | no effect | no reader | not explained yet | page | older docs |
|---|---|---|---|---|---|---|---|---|
| basePosition | 220 | 121 | 120 | 1 | 99 | 0 | [basePosition](basePosition.md) | [constant-team](../re/pes-re-constant-team.md), [defence-leftovers](../re/pes-re-defence-leftovers.md), [defensive-shape-port](../re/pes-re-defensive-shape-port.md), [defensive-shape](../re/pes-re-defensive-shape.md) |
| centeringGet | 1 | 0 | 0 | 0 | 1 | 0 | [centeringGet](centeringGet.md) | [constant-team](../re/pes-re-constant-team.md) |
| combination | 11 (57 values) | 0 | 0 | 0 | 11 | 0 | [combination](combination.md) | [constant-team](../re/pes-re-constant-team.md), [matchlogic](../re/pes-re-matchlogic.md), [setpiece-referee](../re/pes-re-setpiece-referee.md), [team-plans](../re/pes-re-team-plans.md) |
| defence | 36 | 1 | 1 | 0 | 35 | 0 | [defence](defence.md) | [constant-team](../re/pes-re-constant-team.md), [matchlogic](../re/pes-re-matchlogic.md), [setpiece-referee](../re/pes-re-setpiece-referee.md) |
| defenceCover | 33 | 26 | 26 | 0 | 7 | 0 | [defenceCover](defenceCover.md) | [constant-team](../re/pes-re-constant-team.md), [matchlogic](../re/pes-re-matchlogic.md), [setpiece-referee](../re/pes-re-setpiece-referee.md) |
| defenceMark | 77 | 32 | 27 | 5 | 45 | 0 | [defenceMark](defenceMark.md) | [constant-team](../re/pes-re-constant-team.md), [matchlogic](../re/pes-re-matchlogic.md), [playing-styles](../re/pes-re-playing-styles.md), [setpiece-referee](../re/pes-re-setpiece-referee.md) |
| diagonalRun | 21 | 14 | 14 | 0 | 7 | 0 | [diagonalRun](diagonalRun.md) | [constant-team](../re/pes-re-constant-team.md), [matchlogic](../re/pes-re-matchlogic.md), [setpiece-referee](../re/pes-re-setpiece-referee.md) |
| lineBreak | 14 | 0 | 0 | 0 | 14 | 0 | [lineBreak](lineBreak.md) | [constant-team](../re/pes-re-constant-team.md), [setpiece-referee](../re/pes-re-setpiece-referee.md) |
| overlap | 7 | 0 | 0 | 0 | 7 | 0 | [overlap](overlap.md) | [constant-team](../re/pes-re-constant-team.md), [matchlogic](../re/pes-re-matchlogic.md), [setpiece-referee](../re/pes-re-setpiece-referee.md), [team-plans](../re/pes-re-team-plans.md) |
| pairAnime | 34 | 7 | 7 | 0 | 27 | 0 | [pairAnime](pairAnime.md) | [constant-team](../re/pes-re-constant-team.md), [duels-fouls](../re/pes-re-duels-fouls.md), [header-contact-live](../re/pes-re-header-contact-live.md), [matchlogic](../re/pes-re-matchlogic.md) |
| pullAway | 15 | 1 | 1 | 0 | 14 | 0 | [pullAway](pullAway.md) | [constant-team](../re/pes-re-constant-team.md), [setpiece-referee](../re/pes-re-setpiece-referee.md) |
| selectorVision | 6 (30 values) | 6 | 6 | 0 | 0 | 0 | [selectorVision](selectorVision.md) | [pes-ai-map](../re/pes-ai-map.md), [constant-team](../re/pes-re-constant-team.md), [off-ball-port](../re/pes-re-off-ball-port.md), [off-ball](../re/pes-re-off-ball.md) |
| spaceRun | 60 | 51 | 37 | 14 | 9 | 0 | [spaceRun](spaceRun.md) | [attack-leftovers](../re/pes-re-attack-leftovers.md), [constant-team](../re/pes-re-constant-team.md), [matchlogic](../re/pes-re-matchlogic.md), [off-ball](../re/pes-re-off-ball.md) |
| subConcept | 3 (50 values) | 3 | 3 | 0 | 0 | 0 | [subConcept](subConcept.md) | [pes-ai-map](../re/pes-ai-map.md), [constant-team](../re/pes-re-constant-team.md), [matchlogic](../re/pes-re-matchlogic.md), [setpiece-referee](../re/pes-re-setpiece-referee.md) |
| support | 39 (58 values) | 8 | 8 | 0 | 31 | 0 | [support](support.md) | [constant-team](../re/pes-re-constant-team.md), [matchlogic](../re/pes-re-matchlogic.md), [setpiece-referee](../re/pes-re-setpiece-referee.md) |
| teamId | 1 | 0 | 0 | 0 | 1 | 0 | [teamId](teamId.md) | [constant-team](../re/pes-re-constant-team.md), [setpiece-referee](../re/pes-re-setpiece-referee.md) |

### constant_tutorial.bin

| object | fields | with a reader | live | no effect | no reader | not explained yet | page | older docs |
|---|---|---|---|---|---|---|---|---|
| tutorialNone and the 26 of constant_tutorialConsole | 66 (530 values) | 15 | 66 | 0 | 0 | 0 | [tutorialNone](tutorialNone.md) |  |
| tutorialSetting | 1 | 0 | 0 | 0 | 1 | 0 | [tutorialSetting](tutorialSetting.md) |  |

## What dt18 holds

Nine files, nothing else:

| file | objects | is it a knob? |
|---|---|---|
| constant_player.bin | 36 | yes: kicks, touches, duels, dribbling, the keeper |
| constant_match.bin | 27 | partly: ball physics, cursor, throw-in, cameras; several tables that nothing reads |
| constant_team.bin | 16 | yes: positions, runs, marking, team concepts |
| constant_positionCK.bin | 10 | hardly: where the men are put when a corner or free kick is loaded or repeated, not in play |
| constant_positionPK.bin | 5 | hardly: the same for penalties, for the first instants of each one in a shoot-out |
| constant_shootAging.bin | 21 | no: scripted situations for Konami's own test of the shot-block motions |
| constant_stadium.bin | 84 | no for the play: free space around the pitch of each stadium, for walk-on scenes and throw-in and corner run-ups |
| constant_tutorial.bin | 2 | only in training |
| constant_tutorialConsole.bin | 26 | only in training |

The 4cc patch replaces three of them: constant_match, constant_player and constant_team.

## How to read a page

- **For the patch** says what the values of the installed 4cc table that we looked at do, and what some other values would do. If you have another
  version, `tools/dt18_atlas.py` shows yours.
- **in file** is the offset inside the object's record in the unpacked `.bin`; **in memory** the offset inside the object in the
  running game (the first field lies at +0x8, behind the class pointer). They differ where bools are packed and where lists
  lie apart.
- **state**: *live*; *read, switched off* (a `use` field of the same object is off in the stock file, so the value waits);
  *read, result unused* (the exe fetches the value, and what it makes of it goes nowhere);
  *read, no effect at stock*; *no reader found*; *not explained yet*.
- **read by** gives the start address of every function that loads the field, in the unpacked image of PES 2021 1.x that the
  rest of `docs/re` uses. An address is evidence: whoever doubts a line can open it there.
- Statements on a page are seen in code unless they say *measured*, *not proven* or *not known*. What follows for a whole match (more goals, fewer fouls) is reasoned from the calculation and proven only where *measured* stands. The words for what happens on the pitch are
  our reading of the calculation.
- One step of the match is 1/54 s. Abilities are the values in the match, 40 to 99, after condition and tiredness.

## How the readers were searched

1. **Names and offsets.** PES keeps, for each object, the loader of its own development JSON files next to the loader of the
   shipped records. Both were run in an emulator: the first gives name, type and place in memory of every field, the second
   the place in the file. `tools/dev/dt18/fieldmap.py`.
2. **The way in.** All objects hang in one registry with 234 places. There are two functions that hand out an object by its
   number (`141E5D4C0`, `141E5CA20`), called from 379 places. For each call the number was worked out; those that take it from a
   variable ask for a stadium, a tutorial or a position table. A third function, `141E5D430`, turns a **name** into a number; its list holds the
   fifteen position tables and nothing else.
3. **From there** the pointer is followed through registers, the stack, calls and returned values, and each load through it is
   noted with object, offset and instruction, whole-block loads and indexed loads included. `tools/dev/dt18/readers.py`. Where a value is only
   **copied**, the copy was followed too: many copies are never looked at, and those fields are marked *read, result unused*.
4. **Kept pointers.** In a memory image of a running match the addresses of all objects were searched as values. Outside the
   registry and dead stack space only `cursor.o` is kept by somebody, and `trap.o` by a neighbour in the heap.
5. What remains out of sight: code that the copy protection runs in its own machine. A field marked *no reader found* could still be
   read there; nothing so far suggests it, and the pages say where a hard-coded twin of the value was found.

**Proof by running.** Our match repeats exactly: same teams, same seed, same pictures. The same match (extra time, a shoot-out, one foul, one change) was played from the real folder three times, 41,564 pictures each,
all the same, and then from a folder whose fields hold nonsense (`tools/dev/dt18/other_root.py`, `same_match.py`):

| nonsense in | outcome |
|---|---|
| the reader-less fields of `shoot`, `trap`, `grounderpass`, `flypass`, and 38 objects nobody seemed to ask for, the position tables among them | the same match but for the men's places at the beginning of each penalty of the shoot-out: the `positionPK` tables. That is how the third way in was found |
| 410 more reader-less fields, of 25 objects | **another match from picture 1,057 on.** Halving the list led to one field, `throughpass.searchLengthMin`, and from there to a fault in the search: functions with a very large stack lost their arguments. Mended; ten fields of `throughpass` got readers, no other object changed |
| the same without those ten: 1,411 fields of 52 objects, those *read, result unused* among them | the same match, 41,564 of 41,564 pictures |
| `shoot.normalShootGageMax` 70, as a control | another match from picture 5,064 on, 1:0 instead of 0:0 |

139 values without a reader were not among them, because their place in the file was not known then (`rating`, `teamEmotion` and seven others). It is now (`tools/dev/dt18/places.py`), and a match with all 14,994 values scrambled was the same for the 21,586 pictures it was played, about half of it. It was broken off for want of time; the whole one is still to be played.
`teamId` stays out: its field lies beyond its record.

What this cannot show: a table that is used only at loading, in the menus or in a case that did not come up in that match. `injury.o` needs a match with an injury, which is still to be played.

**Two faults of the search, found by running.** It lost its arguments in functions with a very large stack frame (ten fields of `throughpass`), and it lost what lies behind a pointer when a function ends in a jump to another
(`basePosition.mfLineScore_adjustMax`). Both are mended, and the last kind of blind spot, calls through a table of functions and pointers stored elsewhere, was looked through by hand: ten calls and nine stores, none of which hands on a table with
an unread field. 

**The final proof.** With the mended search, all 14,855 values that it calls unread or without effect, and whose place in the file we know, held nonsense **at the same time**, every one of them really different from the installed value. The match was the
same as from the real folder: 41,564 of 41,564 pictures, in the ball, the men, the display, the cameras and everything else but load times. The partial runs in the table came before it; in them 655 whole numbers happened to hold the test value already.

A search that finds a reader is not yet an explanation, so the calculation was then read function by function, with the
decompiler, and checked in the machine code where the decompiler had to guess.
