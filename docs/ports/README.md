# What has been built from PES

Reports of the work that put PES's behaviour into this project: today's match first, then the history before it. For what PES itself does, subject by
subject, start at the [overview of how PES does things](../re/README.md).

The reports are working notes: they quote addresses in PES's program, branch names and test names. "Proven" or "bit-exact" in them means that the
project's code and PES's, given the same inputs, wrote the same bytes.

## Today's match

PES's own match, run as a program of its own and drawn by Godot ([architecture](../architecture.md)). "Current" below means the report describes what runs
today; "open" names what it left undone.

### The match program and its building

| report | covers | state |
|---|---|---|
| [the match program and the Godot scene](pes-port-MatchInGf.md) | how the match gets on the screen | current; fingers, spin and faces continue in the player details below |
| [freehand formations](pes-port-Freehand.md) | any player in any position anywhere, our own addition; what PES's limits are and where the engine broke without them | current |
| [building PES's code](pes-port-LayerBuild.md) | turning the whole frame into C++ with one command | current |
| [starting without the captured menu state](pes-port-StartWithoutState.md) | what a match takes from it, who made that, and how far PES's own start gets | list done, not built |
| [our own code cut into readable parts](pes-port-CleanOwnCode.md) | where the code of the match program moved | current |
| [what translating a whole frame left out](pes-port-TranslatorGaps.md) | translator gaps | history: the layer is now built from a list of functions |

### How players decide and move

PES's players decide by rules, not by scores; the [overview of how PES does things](../re/README.md) tells them subject by subject.

| report | covers | state |
|---|---|---|
| [how a player decides](how-players-decide.md) | the man on the ball, the defender and the goalkeeper, each rule with its number | current; some passes are not read yet |
| [where players stand without the ball](readable-positioning.md) | PES's steps for placing a team, which of them are rewritten by hand | current |
| [the first touch and who has the ball](pes-port-BallAtTheFoot.md) | rewritten by hand | current; open: the choice of the first touch |
| [how a player moves](pes-port-Movement.md) | what is rewritten by hand and what comes next | current |

### The match, the coaches and the teams

| report | covers | state |
|---|---|---|
| [the match as a sequence](pes-port-CleanMatchFlow.md) | the steps of stoppages, clock, computer coach, set-piece takers and wall | current |
| [the two coaches' orders](pes-port-CoachMode.md) | tactics, substitutions, the game plan, keys, repeating a match | current |
| [any two teams](pes-port-AnyTeams.md) | how two other teams are put into PES's match | current |
| [a match's life run offline](pes-port-MatchLife.md) | loading, replay, whole frames | study |
| [a match PES loads itself](pes-port-KickOff.md) | the menus' messages | unfinished |

### On screen and in the ears

| report | covers | state |
|---|---|---|
| [cameras](pes-port-MatchCamera.md) | cameras, replays, goal scenes, wipes, the walk-in | current; open: faces, the end of a wipe, the replay banner, depth of field, net shake |
| [on-screen display](pes-port-MatchHud.md) | score, popup screens, names, debug display | current; open: parts of the popups, power gauge |
| [light](pes-port-Lighting.md) | PES's light on every material | current; open: shade too dark, sky |
| [grass and corner flags](pes-port-MatchGrass.md) | 3D grass | current |
| [the pitch's colour](pes-port-MatchGround.md) | colour and textures of the pitch | current |
| [how players are dressed](pes-port-MatchPeople.md) | kits, names, appearance | current; open: flag cloth, captain's armband, accessories |
| [player details](pes-port-ManDetails.md) | the ball's turn, face packs and boots, eyes and mouth, hands | current; the hands are corrected in the next report |
| [hands and hair](pes-port-HandsAndHair.md) | hands and forearms, hair, beards, boots | current; open: the hair's blur, glass |
| [crowd](pes-port-MatchAudience.md) | the crowd | current; open: choice of poses, more animations |
| [sound](pes-port-MatchAudio.md) | PES's sounds in its match | current; open: footsteps, voices, chants, announcer |

### Earlier studies of running PES's frame

Studies for running PES's frame inside the earlier simulation; today `pes_match` runs the frame on captured memory instead:
[above the player jobs](pes-port-FrameLoop.md), [each player's job](pes-port-FramePlayer.md), [each team's job](pes-port-FrameTeam.md). Also from that
time: [players pushing each other](pes-port-ContactPush.md), whose call was never wired.

## Tools

Tools still in the repository; the figures in these reports are those of their day.

- [the old test gate's cache](pes-tool-GateCache2.md)
- [survey mode, listing untranslated functions](pes-tool-SurveyTool.md)
- [making up test states](pes-tool-SynthTool.md)

## History: the earlier simulation

Everything below ported PES behaviour into the earlier GameplayFootball simulation (`src/sim`), which was deleted on 24 December 2026 (its last state is
tagged `old-simulation`). The reports stay for what they say about PES; their code, tests, branches and counts are gone. Each line is one line of work, its
reports numbered in order. Branch names and "GF" in them mean that simulation.

### How players decide

On the ball a player makes a plan, orders what he could do and takes the first thing no rule forbids ([more](../re/README.md#how-a-player-on-the-ball-decides)).

- [inputs of the man on the ball's lane search](pes-port-A4LaneInputs.md)
- [the forced clearance, checked on real calls](pes-port-ForcedClearReal.md)
- when the man on the ball must clear: [1](pes-port-ForcedClear.md) [2](pes-port-ForcedClear2.md) [3](pes-port-ForcedClear3.md) [4](pes-port-ForcedClear4.md)

### Passing

Who a pass goes to depends on how open each mate is ([more](../re/README.md#passing)).

- a pass lane and ball holder case: [1](pes-port-Kind8Lane.md) [2](pes-port-Kind8Lane2.md) [3](pes-port-Kind8Lane3.md) [4](pes-port-Kind8Lane4.md) [5](pes-port-Kind8Lane-r3-addendum.md)
- the aim of a pass: [1](pes-port-PassLane1.md) [2](pes-port-PassLane2.md) [3](pes-port-PassLane3.md)
- [the lane of a cross](pes-port-CrossLane.md)
- [the lane search](pes-port-LanePort.md)
- [the pass receiver](pes-port-PassArrival.md)
- the pass receiver: [1](pes-port-PassReceiver.md) [2](pes-port-PassReceiver2.md) [3](pes-port-PassReceiver3.md)
- the passes of the man on the ball on the lane search: [1](pes-port-A4Lanes.md) [2](pes-port-A4Lanes3.md)
- [why pass accuracy jumped](pes-bisect-accuracy.md)

### Shooting and penalties

Whether to shoot follows fixed rules; penalty aim goes wrong by chance ([more](../re/README.md#shooting)).

- [penalty aim error](pes-port-PenaltyScatter.md)
- [penalty aim in the shoot-out](pes-port-PenaltyIntegrate.md)

### Kicking

A kick strays by the player's skill, the pressure on him and how he meets the ball ([more](../re/README.md#striking-the-ball)).

- body joints during a kick: [1](pes-port-KickJoints.md) [2](pes-port-KickJoints2.md)
- [body movement of a kick](pes-port-KickRoot.md)
- [choosing the kick](pes-port-KickChooser.md)
- [combining what hampers a kick](pes-port-KickSoftMin.md)
- further terms of kick errors: [1](pes-port-KickTerms.md) [2](pes-port-KickTerms2.md)
- how the situation makes a kick harder: [1](pes-port-KickQ.md) [2](pes-port-KickQ2.md)
- inputs of the kick scatter: [1](pes-port-KickInputs.md) [2](pes-port-KickInputs2.md) [3](pes-port-KickInputs3.md)
- [kick chooser running in a match](pes-port-KickCutover.md)
- [kick motions](pes-port-KickMotion.md)
- [last differences of the kick chooser](pes-port-KickWindow.md)
- [the header's request](pes-port-KickHeader.md)
- [the kick, frame by frame](pes-port-KickTick.md)
- the kinds of kick: [1](pes-port-KickKind.md) [2](pes-port-KickKind2.md)
- which motion a kick takes: [1](pes-port-KickBranch.md) [2](pes-port-KickBranch2.md)

### Ball flight

The ball's whole flight is worked out when it is touched ([more](../re/README.md#the-flight-of-the-ball-headers-posts-and-nets)).

- a ball whose spin ran away: [1](pes-fix-SpinRunaway.md) [2](pes-fix-SpinRunaway-2.md)
- [ball spin from kicks and contact](pes-ball-A1Spin.md)
- [the ball lifting off after landing](pes-a1t2-Liftoff.md)
- [the ball's spin limit and rolling](pes-a1t4b-Liftoff.md)

### First touch, trapping and loose balls

Only the soonest men may take a ball, and Ball Control decides how clean the touch is ([more](../re/README.md#the-first-touch-and-loose-balls)).

- [a match stuck on a loose ball](pes-port-LooseBall.md)
- body contact in a trap: [1](pes-port-TrapContact.md) [2](pes-port-TrapContact2.md) [3](pes-port-TrapContact4.md) [4](pes-port-TrapContact5.md) [5](pes-port-TrapContact7.md) [6](pes-port-TrapContact8.md) [7](pes-port-TrapContact9.md) [8](pes-port-TrapContact10.md)
- [data the trap reads](pes-port-TrapData.md)
- open inputs of the trap: [1](pes-port-TrapOpen.md) [2](pes-port-TrapOpen2.md)
- [reaching a loose ball that lies still](pes-port-FirstTouch.md)
- running PES's trap in a match: [1](pes-port-TrapTick.md) [2](pes-port-TrapTick2.md) [3](pes-port-TrapTick4.md) [4](pes-port-TrapTick5.md) [5](pes-port-TrapTick6.md) [6](pes-port-TrapTick7.md) [7](pes-port-TrapTick8.md) [8](pes-port-TrapTick9.md) [9](pes-port-TrapTick10.md) [10](pes-port-TrapTick11.md) [11](pes-port-TrapTick12.md)
- switching to PES's trap: [1](pes-port-TrapCutover.md) [2](pes-port-TrapCutover2.md) [3](pes-port-TrapCutover3.md)
- the control touch: [1](pes-port-TrapChain.md) [2](pes-port-TrapChain2.md) [3](pes-port-TrapChain3.md)
- [the trap action, frame by frame](pes-port-TrapS5.md)
- [the trap in the simulation](pes-port-TrapGF.md)
- [the trap replayed](pes-port-TrapReplay.md)
- [the trap's state](pes-port-TrapP.md)
- [trap motions](pes-port-TrapClipPort.md)
- trapping a ball at rest: [1](pes-port-RestingBall2.md) [2](pes-port-RestingBall3.md) [3](pes-port-RestingBall4.md) [4](pes-port-RestingBall5.md) [5](pes-port-RestingBall6.md)
- trapping refused and stalls: [1](pes-port-StallTrap.md) [2](pes-port-StallTrap2.md) [3](pes-port-StallTrap3.md) [4](pes-port-StallTrap4.md) [5](pes-port-StallTrap5.md) [6](pes-port-StallTrap6.md) [7](pes-port-StallTrap7.md) [8](pes-port-StallTrap8.md) [9](pes-port-StallTrap9.md) [10](pes-port-StallTrap10.md) [11](pes-port-StallTrap11.md) [12](pes-port-StallTrap12.md) [13](pes-port-StallTrap13.md) [14](pes-port-StallTrap14.md)
- which players may trap: [1](pes-port-TrapAdmit.md) [2](pes-port-TrapAdmit2.md)
- who picks up a slow loose ball: [1](pes-port-OwnerPickup.md) [2](pes-port-OwnerPickup2.md)

### Dribbling

Dribbling and feints are decisions of the man on the ball ([more](../re/README.md#dribbling-and-feints)).

- [further cases of the dribble](pes-port-DribbleArms.md)
- how a dribble is proposed: [1](pes-port-DribbleProposal.md) [2](pes-port-DribbleProposal2.md) [3](pes-port-DribbleProposal3.md) [4](pes-port-DribbleProposal4.md) [5](pes-port-DribbleProposal5.md) [6](pes-port-DribbleProposal6.md) [7](pes-port-DribbleProposal7.md)
- [how the dribble is chosen](pes-port-A4Walk.md)

### Movement

A motion carries each player at his pace ([more](../re/README.md#running-and-movement)).

- checking the stepping motions: [1](pes-port-StepAudit.md) [2](pes-port-StepAudit2.md) [3](pes-port-StepAudit3.md) [4](pes-port-StepAudit4.md) [5](pes-port-StepAudit5.md) [6](pes-port-StepAudit6.md)
- stepping merged into the team update: [1](pes-port-StepLand.md) [2](pes-port-StepLand2.md)
- the orders of the movement machine: [1](pes-port-ClipWords.md) [2](pes-port-ClipWords-r2.md) [3](pes-port-ClipWords-r3.md)
- [the stepping states](pes-port-StepFamily.md)
- turning and stepping: [1](pes-port-MoveStepCell.md) [2](pes-port-MoveStepCell2.md) [3](pes-port-MoveStepCell3.md) [4](pes-port-MoveStepCell4.md)

### Attacking runs

Runs behind the line, counters and runs from midfield ([more](../re/README.md#runs-off-the-ball-and-support)).

- [attacking runs](pes-port-AIRuns.md)

### Team shape, team moves and tactics

The settings of the team sheet move the lines and switch team moves ([more](../re/README.md#team-shape-and-tactics)).

- [attack level](pes-port-MentalityPort.md)
- [attack level: how many go forward](pes-port-MentalityQ1.md)
- [attack level: the forward line](pes-port-MentalityF1.md)
- [corner order and pass targets](pes-port-TeamSliceC.md)
- [first wave of team AI](pes-port-Wave1Team.md)
- [lists of nearest players](pes-port-NearestList.md)
- [players' roles](pes-port-RoleArrays.md)
- [team moves (concepts)](pes-port-AIConcepts.md)
- [the support timers](pes-port-TeamT2.md)
- [the team level](pes-port-A4Level.md)
- the team update: [1](pes-port-TeamTick.md) [2](pes-port-TeamTick2.md) [3](pes-port-TeamTick3.md) [4](pes-port-TeamTick4.md) [5](pes-port-TeamTick5.md) [6](pes-port-TeamTick6.md) [7](pes-port-TeamTick7.md)

### Defending: pressing, tackling, clearing

One man faces the carrier, a second helps from behind ([more](../re/README.md#defending-marking-pressing-and-tackling)).

- movement, tackle and contact push: [1](pes-port-WalkLane1.md) [2](pes-port-WalkLane3.md) [3](pes-port-WalkLane4.md) [4](pes-port-WalkLane5.md) [5](pes-port-WalkLane6.md) [6](pes-port-WalkLane7.md) [7](pes-port-WalkLane8.md) [8](pes-port-WalkLane9.md) [9](pes-port-WalkLane10.md) [10](pes-port-WalkLane11.md) [11](pes-port-WalkLane12.md)
- pressing that stopped working: [1](pes-port-StallRegress2.md) [2](pes-port-StallRegress4.md) [3](pes-port-StallRegress6.md) [4](pes-port-StallRegress7.md)
- [switching to PES's pressing](pes-port-PressCut.md)
- the clearance: [1](pes-port-EndClear.md) [2](pes-port-EndClear2.md) [3](pes-port-EndClear3.md)
- [the clearance on the simulation's memory](pes-port-WorldWindow2.md)
- the press action step by step: [1](pes-port-PressLane.md) [2](pes-port-PressLane2.md) [3](pes-port-PressLane2-final.md) [4](pes-port-PressLane2-tick.md) [5](pes-port-PressLane3.md) [6](pes-port-PressLane6.md) [7](pes-port-PressLane7.md) [8](pes-port-PressLane8.md) [9](pes-port-PressLane9.md) [10](pes-port-PressLane10.md) [11](pes-port-PressLane11.md) [12](pes-port-PressLane12.md)
- the press in the translated layer: [1](pes-port-RecordLane1.md) [2](pes-port-RecordLane2.md) [3](pes-port-RecordLane3.md)
- the pressing AI: [1](pes-port-PressAI.md) [2](pes-port-PressAI2.md) [3](pes-port-PressAI3.md)
- [the second presser](pes-port-FarChasePress.md)
- [the second presser, handover](pes-port-FarChasePressMain.md)
- [whether a tackle reaches](pes-port-TackleContact.md)

### Contact

Players push each other; hard enough, one stumbles or falls ([more](../re/README.md#contact-falls-tiredness-and-injuries)).

- [players pushing each other apart](pes-port-SepLane1.md)

### Goalkeeper

He comes out when he can get there first, and saves with the first thing he can do ([more](../re/README.md#goalkeepers)).

- [the goalkeeper](keeperport2.md)

### Referee: fouls, cards, offside

Every contact gets points that decide foul and card ([more](../re/README.md#the-referee)).

- fouls and offside: [1](pes-port-FoulOffside.md) [2](pes-port-FoulOffside3.md) [3](pes-port-FoulOffside4.md)
- [how referee and linesmen move](pes-port-OfficialsMotion.md)
- [offside detection](offside-port.md)
- [proof of the judge's card](pes-port-CardProof.md)
- replaying referee calls: [1](pes-port-RefReplay.md) [2](pes-port-RefReplay2.md) [3](pes-port-RefReplay3.md)
- [switching to PES's punishment](pes-port-SanctionSwitch.md)
- [the punishment after a foul](pes-port-FoulSanction.md)
- the referee's judge: which card: [1](pes-port-CardLevel.md) [2](pes-port-CardLevel2.md) [3](pes-port-CardLevel3.md) [4](pes-port-CardLevel4.md) [5](pes-port-CardLevel5.md) [6](pes-port-CardLevel6.md)
- [the whistle for a foul](pes-port-CardWhistle.md)
- [which ball events the judge reads](pes-port-JudgeEvents.md)

### Restarts and the course of a match

Each stoppage runs through fixed steps ([more](../re/README.md#the-course-of-a-match-clock-restarts-set-pieces)).

- [a keeper stuck at a goal kick](pes-port-DeadBall.md)
- [a throw-in given again at the line, restart delays](pes-fix-RestartRef.md)
- [a throw-in taker lifted off the spot](pes-port-StallAnkle3.md)
- [extra time and shoot-out settings](pes-port-ForfeitSettings.md)
- [forfeit when too few players remain](pes-port-ForfeitOrder.md)
- [set-piece takers, throw-in carry and motion frame](pes-port-DodgeGate.md)
- stoppages: throw-in, kick-off: [1](pes-port-StoppageFlow2.md) [2](pes-port-StoppageFlow4.md)
- [the goal kick](pes-goalkick-GoalKickPort.md)
- [the whistle and the end of a stoppage](pes-port-A6Whistle.md)
- [throw-in and restart faults](pes-port-RegressA.md)

### Player abilities, styles and data

Abilities, playing styles and skills change particular decisions ([more](../re/README.md#player-abilities-styles-skills-and-form)).

- [computer playing styles](pes-fix-ComStyleGaps.md)
- [player data from the edit save](pes-port-EditSaveFields.md)
- [playing styles and player data](pes-port-DribbleRow.md)
- [playing styles switched to PES's rules](pes-port-StyleCutover2.md)
- [playing-style gate](pes-port-StylePort.md)
- [stock tuning values written into code](pes-port-StockConst.md)

### Animation

Motions are chosen from PES's tables and blended ([more](../re/README.md#animation)).

- [blending into a new motion](pes-port-BlendLane1.md)
- [handover of the animation work](pes-port-OneWorldSeries.md)
- how motions move the body: [1](pes-port-RootMotion.md) [2](pes-port-RootMotion2.md) [3](pes-port-RootMotion3.md)
- [motions on players of the simulation](pes-port-ClipOwner.md)
- PES's animation engine posing the players: [1](pes-port-AnimeLayer.md) [2](pes-port-AnimeLayer2.md) [3](pes-port-AnimeLayer3.md) [4](pes-port-AnimeLayer4.md) [5](pes-port-AnimeLayer5.md) [6](pes-port-AnimeLayer6.md) [7](pes-port-AnimeLayer7.md) [8](pes-port-AnimeLayer7-adjtick.md) [9](pes-port-AnimeLayer7-checkpoint.md) [10](pes-port-AnimeLayer7-steer.md) [11](pes-port-AnimeLayer8.md) [12](pes-port-AnimeLayer9.md) [13](pes-port-AnimeLayer10.md) [14](pes-port-AnimeLayer11.md)
- [players' own signature motions](pes-port-SignatureAnims.md)
- reading motion records: [1](pes-port-MotionClips.md) [2](pes-port-MotionClips2.md)
- [switching to one animation chain](pes-port-OneChainCut.md)

### Goal and foul scenes

Scenes are built from PES's tables ([more](../re/README.md#goal-scenes-cutscenes-and-replays)).

- choosing scenes the PES way: [1](pes-port-CutsceneHybrid.md) [2](pes-port-CutsceneHybrid2.md) [3](pes-port-CutsceneHybrid3.md) [4](pes-port-CutsceneHybrid4.md)
- [fixes of failing scenes](pes-port-CutsceneFix.md)
- [goal and foul scenes on screen](pes-port-CutsceneFrames.md)
- goal scene choice and placement: [1](pes-port-CutLane.md) [2](pes-port-CutLane2-r2.md) [3](pes-port-CutLane3.md) [4](pes-port-CutLane3b.md) [5](pes-port-CutLane3c.md) [6](pes-port-CutLane4.md) [7](pes-port-CutLane5.md) [8](pes-port-CutLane6.md) [9](pes-port-CutLane7.md) [10](pes-port-CutLane8.md) [11](pes-port-CutLane9.md) [12](pes-port-CutLane10.md)
- loading the scene library: [1](pes-port-CutsceneAnchor1.md) [2](pes-port-CutsceneAnchor2.md) [3](pes-port-CutsceneAnchor3.md) [4](pes-port-CutsceneAnchor4.md) [5](pes-port-CutsceneAnchor5.md) [6](pes-port-CutsceneAnchor6.md) [7](pes-port-CutsceneAnchor7.md) [8](pes-port-CutsceneAnchor8.md) [9](pes-port-CutsceneAnchor9.md) [10](pes-port-CutsceneAnchor10.md) [11](pes-port-CutsceneAnchor11.md) [12](pes-port-CutsceneAnchor12.md) [13](pes-port-CutsceneAnchor13.md) [14](pes-port-CutsceneAnchor14.md) [15](pes-port-CutsceneAnchor15.md) [16](pes-port-CutsceneAnchor16.md) [17](pes-port-CutsceneAnchor17.md)
- [the camera line of a goal scene](pes-port-CutsceneLine.md)
- [the goal camera on the beaten keeper](pes-port-CameraKeeper.md)
- [the scene camera's starting point](pes-port-CutsceneCam.md)
- when a scene starts, steps and ends: [1](pes-port-CutsceneTiming.md) [2](pes-port-CutsceneTiming2.md) [3](pes-port-CutsceneTiming3.md) [4](pes-port-CutsceneTiming4.md) [5](pes-port-CutsceneTiming5.md) [6](pes-port-CutsceneTiming6.md) [7](pes-port-CutsceneTiming7.md)
- where a goal scene is placed: [1](pes-port-CutAnchor.md) [2](pes-port-CutAnchor2.md) [3](pes-port-CutAnchor3.md) [4](pes-port-CutAnchor4.md) [5](pes-port-CutAnchor5.md) [6](pes-port-CutAnchor6.md)
- [which scene is chosen](pes-port-CutsceneSelect.md)

### Replays

Replays play back recorded positions.

- recording for replays: [1](pes-port-ReplayRecorder1.md) [2](pes-port-ReplayRecorder2.md) [3](pes-port-ReplayRecorder3.md) [4](pes-port-ReplayRecorder4.md)
- replay frames on screen: [1](pes-port-PresReplay.md) [2](pes-port-PresReplay2.md) [3](pes-port-PresReplay3.md) [4](pes-port-PresReplay4.md) [5](pes-port-PresReplay5.md) [6](pes-port-PresReplay6.md) [7](pes-port-PresReplay7.md) [8](pes-port-PresReplay8.md) [9](pes-port-PresReplay9.md) [10](pes-port-PresReplay10.md) [11](pes-port-PresReplay11.md) [12](pes-port-PresReplay12.md) [13](pes-port-PresReplay13.md) [14](pes-port-PresReplay14.md) [15](pes-port-PresReplay15.md) [16](pes-port-PresReplay16.md) [17](pes-port-PresReplay17.md) [18](pes-port-PresReplay18.md) [19](pes-port-PresReplay19.md) [20](pes-port-PresReplay20.md) [21](pes-port-PresReplay21.md) [22](pes-port-PresReplay22.md)
- the replay system: [1](pes-port-ReplayRuntime1.md) [2](pes-port-ReplayRuntime2.md) [3](pes-port-ReplayRuntime3.md) [4](pes-port-ReplayRuntime4.md) [5](pes-port-ReplayRuntime5.md) [6](pes-port-ReplayRuntime6.md) [7](pes-port-ReplayRuntime7.md) [8](pes-port-ReplayRuntime8.md)

### Cameras

The match camera follows a target; scenes have cameras of their own ([more](../re/README.md#cameras)).

- PES's scripted camera for scenes: [1](pes-port-ProcCamera.md) [2](pes-port-ProcCamera2.md) [3](pes-port-ProcCamera3.md) [4](pes-port-ProcCamera4.md) [5](pes-port-ProcCamera5.md) [6](pes-port-ProcCamera6.md) [7](pes-port-ProcCamera7.md) [8](pes-port-ProcCamera8.md)
- the scene camera files: [1](pes-port-FdcCamera.md) [2](pes-port-FdcCamera2.md) [3](pes-port-FdcCamera3.md) [4](pes-port-FdcCamera4.md) [5](pes-port-FdcCamera5.md)
- [which cameras a scene uses](pes-port-CameraSelect.md)

### On screen

- [the match clock on screen](pes-port-Presentation.md)

### Stadium

- [which stadium a home team plays in](pes-fix-B6Stadium.md)

### Game files

Which file the game reads when several have it.

- [a fault reading a package file](pes-fpk-FpkBounds.md)
- [sider's folders made opt-in](pes-port-VfsRoots.md)
- [the order files are read in, with sider](pes-port-VfsOrder.md)
- [which files the game reads by default](pes-port-VfsDefault.md)

### Stalls of the old simulation

Matches that stopped, and merging abandoned work.

- [a match that hung](pes-port-StallHang.md)
- matches that stopped in open play: [1](pes-port-StallLive2.md) [2](pes-port-StallLive5.md) [3](pes-port-StallLive6.md) [4](pes-port-StallLive10.md) [5](pes-port-StallLive11.md) [6](pes-port-StallLive14.md) [7](pes-port-StallLive20.md)
- matches that stopped: breaking the stalls: [1](pes-port-StallBreaker.md) [2](pes-port-StallBreaker4.md) [3](pes-port-StallBreaker5.md) [4](pes-port-StallBreaker7.md)
- [what was kept from two abandoned branches](pes-a3-salvage-table.md)
- [wiring up one part of the simulation](pes-fix-A2Wiring.md)

### PES's memory

Copies of PES's records in the simulation.

- match data in the simulation's copy of memory: [1](pes-port-MatchInfo.md) [2](pes-port-MatchInfo2.md) [3](pes-port-MatchInfo3.md) [4](pes-port-MatchInfo4.md) [5](pes-port-MatchInfo5.md) [6](pes-port-MatchInfo6.md)
- [one shared copy of PES's memory](pes-port-OneWorld.md)
- [one table's port](pes-port-S1Port.md)
- [record layouts from live captures](pes-port-RecordMap.md)
- [the shared memory, first revival](pes-port-OneWorldCut4.md)
- [the team record's layout](pes-port-RecordLayout.md)

### Translator, proofs and tools

Turning PES's code into C++ and proving it equal.

- [a fault in the comparison build](pes-port-AOFix.md)
- [a fault of the old test gate](pes-port-GateFix1.md)
- [a missing part of the image in the tools](pes-port-ImageGap.md)
- [a start-up detail of the translated program](pes-port-BootAtexit.md)
- [captures with the engine's lists](pes-port-RegCapture.md)
- [comparing calls on their own memory](pes-port-SnapDiff.md)
- corrections carried into older reports: [1](pes-doc-propagation.md) [2](pes-doc-propagation-r3.md) [3](pes-doc-propagation-r4.md)
- first measurements of translating whole functions: [1](pes-port-Pilot.md) [2](pes-port-Pilot2.md) [3](pes-port-Pilot3.md)
- [fixing earlier reading of the program](pes-port-CrawlFix.md)
- [full memory snapshots](pes-port-FullSnap.md)
- [keeping and deleting captures](pes-port-RetentionLane1.md)
- [measuring how like PES the simulation played](pes-port-Parity.md)
- [measuring over many memory captures](pes-port-Captures.md)
- [memory of a call for replaying it](pes-port-CallDelta.md)
- models of Windows calls: [1](pes-port-ImportModel.md) [2](pes-port-ImportModel2.md) [3](pes-port-ImportModel3.md) [4](pes-port-ImportModel4.md)
- [no silent translation gaps](pes-port-XlateLoud.md)
- [progress of that list](pes-port-LedgerCredit.md)
- [proofs from recorded calls](pes-port-TracedCases.md)
- [reading tables of the image](pes-port-SwitchTables.md)
- [recorded calls as the proof floor](pes-port-TracedDiff.md)
- replaying live snapshots: [1](pes-port-RvReplay.md) [2](pes-port-RvReplay2.md) [3](pes-port-RvReplay3.md) [4](pes-port-RvReplay4.md)
- [running a frame in an emulator](pes-port-Emulate.md)
- running a whole frame: [1](pes-port-FrameRoot.md) [2](pes-port-FrameRoot2.md) [3](pes-port-FrameRoot3.md)
- [six parts through the translation pipeline](pes-port-PureRollout.md)
- small tool fixes: [1](pes-port-ToolFixes.md) [2](pes-port-ToolFixes2.md)
- [speeding up the old test gate](pes-port-GateSpeed.md)
- [test runs of functions that change the game](pes-port-Impure.md)
- test setups made from the image: [1](pes-port-SpecGen.md) [2](pes-port-SpecGen2.md)
- the list of which functions are done: [1](pes-port-Ledger.md) [2](pes-port-Ledger3.md)
- [the pilot translator fixed](pes-port-PilotFix.md)
- [the program image and its checker](pes-port-ImageDump.md)
- [tracing a frame from real captures](pes-port-FrameTrace.md)
- [translated code using the simulation's memory](pes-port-NativeSeam.md)
- translator faults found on real calls: [1](pes-port-RealFix.md) [2](pes-port-RealFix2.md)
- [typing functions from open-play calls](pes-port-OpenPlay.md)
- [what the bit-exact proofs prove](pes-port-Coverage.md)
- [whether real calls give better coverage](pes-port-RealCases.md)
- [whether real memory gives better test coverage](pes-port-ArgState2.md)
