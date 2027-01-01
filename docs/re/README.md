# How PES 2021 does things

What PES 2021 does in a match and how it is put together, as read in its program and its files. Each subject below says it in plain words and then links the
detailed reports.

The reports are working evidence, written for people who port PES: they quote addresses in its program (such as `0x1404B88B0`), which you do not need to follow
the text. Each claim is marked **OBS** (observed, and how) or **INF** (inferred, with how sure); where a later report found an earlier one wrong, it says so.
Values from the game are quoted as evidence.

Reports from before 24 December 2026 compare PES with "GF", "GameplayFootball" or `src/sim`: the project's earlier simulation, which was deleted that day. What
they say about PES still holds.

Elsewhere: [the atlas](../atlas/README.md) says what every tuning value changes, [the port reports](../ports/README.md) what has been built,
[the render reports](../render/README.md) how PES draws, [the plans](../plans/README.md) are history.

## Subjects

[How a player on the ball decides](#how-a-player-on-the-ball-decides) · [Passing](#passing) · [Shooting](#shooting) · [Striking the ball](#striking-the-ball) · [The flight of the ball, headers, posts and nets](#the-flight-of-the-ball-headers-posts-and-nets) · [The first touch and loose balls](#the-first-touch-and-loose-balls) · [Dribbling and feints](#dribbling-and-feints) · [Running and movement](#running-and-movement) · [Runs off the ball and support](#runs-off-the-ball-and-support) · [Team shape and tactics](#team-shape-and-tactics) · [Defending: marking, pressing and tackling](#defending-marking-pressing-and-tackling) · [Contact, falls, tiredness and injuries](#contact-falls-tiredness-and-injuries) · [Goalkeepers](#goalkeepers) · [The referee](#the-referee) · [The course of a match: clock, restarts, set pieces](#the-course-of-a-match-clock-restarts-set-pieces) · [Player abilities, styles, skills and form](#player-abilities-styles-skills-and-form) · [Animation](#animation) · [Goal scenes, cutscenes and replays](#goal-scenes-cutscenes-and-replays) · [Cameras](#cameras) · [Sound and crowd](#sound-and-crowd) · [Stadium, pitch, grass, light and weather](#stadium-pitch-grass-light-and-weather) · [Players' looks: kits, faces and shading](#players-looks-kits-faces-and-shading) · [Menus and screens](#menus-and-screens) · [Tuning values](#tuning-values) · [File formats](#file-formats) · [PES's memory](#pess-memory) · [How PES was read](#how-pes-was-read) · [History](#history-the-earlier-simulation)

## How a player on the ball decides

He first sets himself a plan: look for the shot, cross, play it long, play through the defence, go past his man. The plan puts what he could do in an order,
and he does the first thing on that list that no rule forbids. There are no points: nothing is weighed against anything else. Some plans also need luck, with a
chance that grows with his abilities and skills. Poorer teams think more slowly, so a pass waits up to a second; a shot never waits.

Read first: [how a player decides, rule by rule with its numbers](../ports/how-players-decide.md), [the plan](../../src/pes/carrier_plan/README.md), [the order of the list](../../src/pes/carrier_list/README.md), [the choice](../../src/pes/carrier_choice/README.md).

Reports:

- [index of the whole match AI and how far each system is read](pes-ai-map.md)
- [the player's brain: its parts, which wins, how the order gets to him](pes-re-A4Carrier.md)
- [offside awareness, open decisions of the man on the ball, how runs are scored](pes-re-attack-decisions.md)
- [what the man on the ball decides, and why](pes-re-carrier-ai.md)
- [the single decisions of the man on the ball: dribble, feint, pass kinds, clearance](pes-re-carrier-units.md)
- [player AI: decisions, plans and keepers](pes-re-player-ai.md)

## Passing

Every team-mate gets a mark for how open he is, and the opponent who leaves the pass the least room decides it; a hard or turned pass is easier to cut out.
A pass forward goes to the open man farthest up the pitch (a Classic No. 10 before all others), else into the space ahead of one. Whether a mate gets the ball
into space in front of goal, or a one-two is played, has rules of its own; how many players of a side may run on for a one-two depends on the team's level.

Read first: [what he sees of his passes](../../src/pes/carrier_passes/README.md), [the pass forward](../../src/pes/carrier_forward/README.md), [the pass into space](../../src/pes/carrier_space/README.md), [the pass to a mate in front of goal](../../src/pes/carrier_in_front/README.md), [the one-two](../../src/pes/carrier_one_two/README.md), [what the atlas says passing values change](../atlas/README.md#passing-and-crossing).

Reports:

- [the passes to the back and the safe pass](pes-re-carrier-helpers.md)
- [how PES searches a lane for a pass or a run](pes-re-lane-core.md)
- [what the quiet decisions of the man on the ball read](pes-re-lane-inputs.md)
- [how the lane search is used by the decisions](pes-re-lane-structs.md)
- [the one-two and the direct high ball](pes-re-lane-units2.md)

## Shooting

Whether a player shoots is not left to chance: the same situation gives the same answer. Close to goal he always does; with the goalkeeper on the ground or
busy he does from farther out; from farther still he wants a free way, and from the side his finishing decides. He aims inside one of the posts, and players of
weaker teams aim less well.

Read first: [the decision to shoot](../../src/pes/carrier_shot/README.md), [what the atlas says shooting values change](../atlas/README.md#shooting-and-finishing).

Reports:

- [penalty aim and how it goes wrong](pes-re-penalty-scatter.md)

## Striking the ball

How well a player strikes depends on the ability for that kind of kick, a matching skill, the time he takes and his weaker foot. Opponents close to him,
running across the ball and an awkward body position make the kick stray; the worst go 22.5 degrees wide. Kicking Power counts squared for how hard he can shoot.

Read first: [how well he strikes it](../../src/pes/kick_skill/README.md), [how far a kick strays](../../src/pes/kick_error/README.md), [how hard he can hit it](../../src/pes/kick_speed/README.md), [how opponents hamper him](../../src/pes/kick_pressure/README.md), [the foot meeting the ball](../../src/pes/kick_contact/README.md).

Reports:

- [how far a kick goes wrong](pes-re-kick-accuracy.md)
- [how a man squares up to kick in open play](pes-re-kick-align.md)
- [the run-up to a kick](pes-re-kick-approach.md)
- [the kinds of kick and what the situation adds](pes-re-kick-kinds.md)
- [the speed and spin a kick leaves with](pes-re-kick-launch.md)
- [what goes into the kick's scatter](pes-re-kick-scatter-inputs.md)
- [the chance draws in a kick's error](pes-re-kick-scatter.md)
- [kick and touch: spin, contact, the goal frame](pes-re-kick.md)

## The flight of the ball, headers, posts and nets

When somebody touches the ball, PES works out its whole flight for the next 4.6 seconds (gravity, drag, spin, bounce, roll), and everybody reads from that
track: the players who run to it, the goalkeeper and the referee.

Read first: [the ball's flight, and what changes it](../../src/pes/ball_flight/README.md).

Reports:

- [net and body collisions of the ball, as code that can be rebuilt](pes-re-ball-collision-netbody.md)
- [the ball against posts, nets, boards and players](pes-re-ball-collision.md)
- [where the ball's physics numbers come from](pes-re-ball-constants.md)
- [the bounce, second part](pes-re-ball-contact-2.md)
- [bounce, rolling and the ball off frame and net](pes-re-ball-contact.md)
- [measuring the predicted path of the ball](pes-re-ball-track-live.md)
- [headers and contact levels, observed live](pes-re-header-contact-live.md)
- [how a header is aimed and which motion it takes](pes-re-header.md)

## The first touch and loose balls

Before a man takes the ball PES asks whether he may: only the few soonest to it think of it, after a short wait, and not if somebody better placed is already
taking it. Where his first touch puts the ball depends on how he moved and wants to move; how clean it is depends on Ball Control, the weaker foot and the speed
of the ball.

Read first: [may he take it?](../../src/pes/trap_permission/README.md), [where the first touch goes](../../src/pes/trap_target/README.md), [the error of a first touch](../../src/pes/trap_error/README.md), [which team has the ball](../../src/pes/ball_owner/README.md).

Reports:

- [how far a man reaches for a touch: three of the old simulation's stand-ins checked](pes-decode-TouchReach.md)
- [how far away a man still chases a loose ball](pes-re-far-chase.md)
- [the first touch on a loose ball](pes-re-first-touch.md)
- [when a team keeps or loses the holder of a loose ball](pes-re-holder-clear.md)
- [the holder of the ball: smaller parts](pes-re-holder-leaves.md)
- [how PES scores who holds the ball](pes-re-holder-tree.md)
- [who holds the ball, decoded](pes-re-holder.md)
- [chasing a loose ball, observed live](pes-re-live-farchase.md)
- [receiving a pass](pes-re-receiving.md)
- [trapping: how foot and ball meet](pes-re-trap-contact.md)
- [trapping: what it reads](pes-re-trap-inputs.md)
- [the control touch](pes-re-trap-kind0.md)
- [which trapping motion is picked](pes-re-trap-pick.md)
- [how far a man reaches to trap](pes-re-trap-windows.md)
- [touching a ball at rest](pes-re-walker-touch.md)

## Dribbling and feints

Close dribbling and feints are among the things the man on the ball can choose to do, each with motions of its own.

Read first: [the single decisions of the man on the ball, dribble and feint among them](pes-re-carrier-units.md), [the switches of the close dribble (atlas)](../atlas/dribble.md).

Reports:

- [which values dribbling reads and writes](pes-re-Dribble-inventory.md)

## Running and movement

A player has no speed in metres a second but a pace between a slow walk and his fastest sprint, and his motion carries him. Speed sets his top pace,
Acceleration how quickly he gets there; turning slows him, and without a job at the ball he holds back a little. He goes round team-mates who have more urgent
work.

Read first: [how fast a man runs](../../src/pes/running/README.md), [which motion a moving man takes](../../src/pes/footwork/README.md), [keeping clear of a mate](../../src/pes/avoidance/README.md).

Reports:

- [helpers of the machine that moves a man](pes-re-a3helpers.md)
- [how fast players run, turn and accelerate, as formulas](pes-re-locomotion.md)
- [the machine that moves a man: record and playback](pes-re-movestep-wave1.md)
- [the branches of running](pes-re-runloop-arms.md)
- [the stepping movements and what follows each](pes-re-step-family.md)
- [the stepping states of movement](pes-re-wave1-MovestepStep.md)

## Runs off the ball and support

Runs into space are of several kinds, among them the run behind the last line, the counter after winning the ball and the run from midfield; how many may
make each at once depends on the attack level. One team-mate is told to support the man on the ball, and the Support Range setting pushes the others farther off
him.

Read first: [how support works](../../src/pes/support/README.md), [runs into space (atlas)](../atlas/spaceRun.md), [how many may run at once (atlas)](../atlas/selectorVision.md).

Reports:

- [Extra Frontman: how candidates score in a running match](pes-live-EFPin-scores.md)
- [Extra Frontman: live observation](pes-live-EFPin.md)
- [leftovers of attacking: runs and the man on the ball](pes-re-attack-leftovers.md)
- [the lanes of chance runs](pes-re-chance-lanes.md)
- [the Extra Frontman style: where it counts](pes-re-extra-frontman.md)
- [off-the-ball runs: who runs, when, and where support goes](pes-re-off-ball.md)
- [where a chance run goes: details, part 1](pes-re-run-targets-b1.md)
- [where a chance run goes: details, part 2](pes-re-run-targets-b2.md)
- [where a chance run goes: details, part 3](pes-re-run-targets-b3.md)
- [where a chance run goes: details, part 4](pes-re-run-targets-b4.md)
- [where a chance run goes: shared helpers](pes-re-run-targets-h1.md)
- [when a run is stopped: details, part 1](pes-re-run-targets-s1.md)
- [when a run is stopped: details, part 2](pes-re-run-targets-s2.md)
- [when a run is stopped: details, part 3](pes-re-run-targets-s3.md)
- [where a chance run goes and when it stops](pes-re-run-targets.md)

## Team shape and tactics

PES keeps a shape for the team with the ball and one without it, from the formations the coach drew. The back line follows the ball, the midfield and
forwards keep their distance from it, and the team sheet's settings (Defensive Line, Compactness, attack level, Defensive Style and so on) move and narrow the
lines. Team moves such as overlaps or pressing in groups can be switched on and off one by one.

Read first: [where players stand without the ball, step by step](../ports/readable-positioning.md), [the three lines](../../src/pes/team_lines/README.md), [their width](../../src/pes/line_width/README.md), [places within the lines](../../src/pes/line_places/README.md), [the 46 team moves](pes-re-concept-index.md).

Reports:

- [how a defensive attack level pulls the forwards back](pes-re-attack-level-pull.md)
- [how the forwards are pulled, without the ball](pes-re-blockA-forward-pull.md)
- [the 46 team moves of PES, such as one-twos, overlaps, pressing in groups](pes-re-concept-index.md)
- [the defensive line, the block, pressing, marking, after losing the ball](pes-re-defensive-shape.md)
- [the lines the attack level uses: smaller parts](pes-re-lane-leaves.md)
- [the lines the attack level uses: special cases](pes-re-lane-post.md)
- [the lines without the ball: who sets them](pes-re-lane-writers.md)
- [attack level: two ways a team stands without the ball](pes-re-mentality-blocks.md)
- [attack level: how men change lines, observed live](pes-re-mentality-reclass-live.md)
- [which tactical plan is run, and how a restart starts](pes-re-plan-selector.md)
- [the phases of positioning and who reads them](pes-re-positioning-phases.md)
- [players' roles rebuilt by the attack level](pes-re-role-rebuild.md)
- [who sets a player's role](pes-re-role-writer.md)
- [the team sheet: three formations](pes-re-sheet-triple.md)
- [the team-move table, corrected](pes-re-t12b.md)
- [how the team sheet turns into behaviour](pes-re-tactics.md)
- [tactics, transitions, defensive aggression, match management](pes-re-team-ai-leftovers.md)
- [team plans, runs, pressing and shape](pes-re-team-plans.md)
- [a team winning or losing the ball, and receiving it](pes-re-transitions.md)
- [a team's timer for support](pes-re-treact.md)
- [the tactics sheet](pes-re-wave1-Wave1TSheet.md)

## Defending: marking, pressing and tackling

One man goes to face the player on the ball, and sometimes a second comes from behind him to help, depending on the team's setting and the moment. Tackling is
not left to chance: a list of questions is asked every frame, the standing tackle before the slide. A booked player takes no extra risks, and only the
boldest players slide in their own box.

Read first: [who goes to the man on the ball](../../src/pes/defender_press/README.md), [whether a defender tackles](../../src/pes/defender_tackle/README.md), [where PES decides how a team defends](pes-re-defence-map.md).

Reports:

- [when a counter-attack is called and marking changes](pes-re-counter-trigger.md)
- [covering and offside: open points](pes-re-defence-leftovers.md)
- [where PES decides how a team defends: a map](pes-re-defence-map.md)
- [what a single defender decides: press, tackle, slide, block](pes-re-defender-decisions.md)
- [when a man who got up may tackle again](pes-re-getup-recovery.md)
- [marking: the area a marker watches](pes-re-mark-cone.md)
- [marking: what must be true for it](pes-re-mark-gate.md)
- [marking: what reads the marks](pes-re-mark-readers.md)
- [marking: a player's mark and action](pes-re-mark-slot.md)
- [the table of who marks whom](pes-re-mark-table.md)
- [how a presser standing still is told to run](pes-re-press-cmd.md)
- [who presses: the coordinator](pes-re-press-coord.md)
- [where the presser should go](pes-re-press-eval.md)
- [what the press action reads](pes-re-press-inputs.md)
- [pressing a loose ball from start to end](pes-re-press-life.md)
- [the press, observed live](pes-re-press-live.md)
- [where the press action is built](pes-re-press-owner.md)
- [which kind of tackle](pes-re-tackle-kind.md)

## Contact, falls, tiredness and injuries

A collision ends in nothing, a stumble or a fall, by how far the other man has pushed this one out of his motion and how fast they came together; there is no
chance in that. The highest ball a man can head depends on his Jump and height. Stamina is an energy for the whole match and a short breath; sprinting and
pressing cost most.

Read first: [contact between players](pes-re-contact.md), [stamina](../../src/pes/stamina/README.md), [contact values (atlas)](../atlas/contact.md).

Reports:

- [a player's physical body: collision shapes and ball contact](pes-re-collision.md)
- [player contact: open points closed](pes-re-contact-2.md)
- [contact between players, balance, falls, duels in the air](pes-re-contact.md)
- [the breath a sprint uses up](pes-re-dash-reserve.md)
- [when a man may jump over a challenge](pes-re-dodge-gates.md)
- [the dive and duel simulation: what chance decides](pes-re-duel-sim.md)
- [stamina, tiredness and injuries](pes-re-injury-fatigue.md)
- [jumping over a leg: gate and choice](pes-re-net-dodge.md)
- [when a user-steered man may dodge](pes-re-possession-latch.md)
- [dodging a slide, ported](pes-re-post-dodge.md)
- [how stamina drains and recovers, and injuries](pes-re-stamina-drain.md)
- [stamina, observed live](pes-re-stamina-live.md)
- [how big the body parts are for contact](pes-re-tracked-parts.md)

## Goalkeepers

A goalkeeper comes out when he can get there first, further for an Offensive Goalkeeper than for a Defensive one. With a ball coming at him he does the first
thing on a list that he can do: catch, punch, push away, block or clear, by its speed and his catching. Just after an opponent's kick he can only push it away.

Read first: [when he comes out](../../src/pes/keeper_rush/README.md), [what he saves with](../../src/pes/keeper_save/README.md), [goalkeeper values (atlas)](../atlas/gk.md).

Reports:

- [saves and distribution of the goalkeeper](pes-re-goalkeeper.md)
- [how the keeper gets to the ball at a goal kick and when he kicks](pes-re-goalkick-taker.md)
- [penalty saves and the shoot-out keeper](pes-re-keeper-dive.md)
- [the keeper chasing a ball, observed live](pes-re-live-gk-chase.md)
- [the penalty keeper: dive side, timing, result](pes-re-penalty-keeper.md)

## The referee

The referee gives every contact points for the angle, the speed and what the fouler did, so the same contact always gets the same verdict: a foul, a warning,
a yellow or a red card. He waits a moment to play advantage when the fouled side will get to the ball first;
after a foul worth a yellow card, only for a clear chance. Offside is measured to the body, arms
included, and punished only when the man takes part.

Read first: [fouls and cards](../../src/pes/foul/README.md), [advantage](../../src/pes/referee/README.md), [offside](../../src/pes/offside/README.md), [diving](../../src/pes/dive/README.md), [goals and assists](../../src/pes/goal/README.md).

Reports:

- [the referee: judging, whistle, and the steps of the restart that follow](pes-re-A5Judge.md)
- [duels, fouls, cards, advantage, offside: how they are decided](pes-re-duels-fouls.md)
- [what happens on screen after a foul, a card or an offside](pes-re-foul-choreography.md)
- [officials and injuries: left-over points](pes-re-leftovers-2.md)
- [the minimum of seven players (not found)](pes-re-min-players.md)
- [denying a clear chance, abandoned matches, injury resistance](pes-re-missing-systems.md)
- [the officials and the match ball](pes-re-officials-ball.md)
- [how the match officials are picked](pes-re-officials-pick.md)
- [how offside is detected](pes-re-offside.md)
- [the record of a foul or offside stoppage](pes-re-ref-record.md)
- [who calls the foul and offside stoppage](pes-re-sanction-caller.md)
- [which punishment follows](pes-re-sanction-switch.md)

## The course of a match: clock, restarts, set pieces

Every stoppage is a list of steps: note what happened, show it, put everybody in place, wait for the kick. Time added on is a fixed amount for each kind of
stoppage, not the time it took, and the referee ends a half at a quiet moment. Takers and the wall follow fixed rules; the computer's coach decides how much
to risk and whom to substitute.

Read first: [the steps of a match](../../src/pes/match_steps/README.md), [periods, clock and final whistle](../../src/pes/match_periods/README.md), [set pieces](../../src/pes/set_pieces/README.md), [the restarts](../../src/pes/restart/README.md), [the computer's coach](../../src/pes/computer_coach/README.md).

Reports:

- [halves and the end of time](pes-re-A6Period.md)
- [the match clock, added time, breaks, match speed, clock on screen](pes-re-A6Writers.md)
- [the match clock observed live](pes-re-clock-live.md)
- [the match clock's record](pes-re-clock-record.md)
- [why PES gives corners and goal kicks](pes-re-end-line.md)
- [the pitch measures PES uses](pes-re-fieldinfo.md)
- [the waiting taker of a restart](pes-re-kicker-standby.md)
- [what sets off a kick-off](pes-re-kickoff-trigger.md)
- [stoppages and restarts, observed live](pes-re-live-capture2.md)
- [the flow of a match, observed live](pes-re-live-flow.md)
- [substitutions and the computer coach during a match](pes-re-match-management.md)
- [which side the ball left the pitch](pes-re-out-side.md)
- [the step of a restart](pes-re-restart-step.md)
- [free kicks, corners, penalties and kick-offs, step by step](pes-re-setpiece-choreography.md)
- [who takes a set piece, the run-up, the delivery, the wall](pes-re-setpiece-kicker.md)
- [set pieces and officials](pes-re-setpiece-referee.md)
- [where players stand at set pieces, observed live](pes-re-setpiece-zones-live.md)
- [where players stand at set pieces](pes-re-setpiece-zones.md)
- [substitutions for tired players](pes-re-stamina-subs.md)
- [clock, stoppages and periods](pes-re-tactics-clock.md)
- [who takes a free kick](pes-re-taker-map.md)
- [when the taker of a restart is let go](pes-re-taker-release.md)
- [where the thrower stands at the line](pes-re-throwin-ankle.md)
- [the throw-in from start to end](pes-re-throwin-choreography.md)
- [how fast players walk to a set piece](pes-re-walk-speed.md)

## Player abilities, styles, skills and form

Abilities run from 40 to 99, and what counts in a match is the value after condition and tiredness. Playing styles and skills change particular decisions and movements (some shots are
only open to a player with the skill), height and weight stretch the body, and the condition arrow is set before the match. PES also treats a few players
specially, by their number in its database.

Read first: [which abilities drive what](pes-re-matchlogic.md), [the playing styles](pes-re-playing-styles.md).

Reports:

- [computer playing styles and the player you control](pes-re-com-styles-cursor.md)
- [computer playing styles (the computer's own habits, e.g. trickster)](pes-re-com-styles.md)
- [the condition arrows: first findings](pes-re-condition-arrows.md)
- [the condition arrows: where each arrow starts](pes-re-condition-bands.md)
- [the condition arrows: where a player's value comes from](pes-re-condition-import.md)
- [the condition arrows: how chance decides them](pes-re-condition-roll.md)
- [the condition arrows: who sets them](pes-re-condition-writer.md)
- [which abilities drive which behaviour, tactics, the ball](pes-re-matchlogic.md)
- [physique: an independent check](pes-re-physique-helpers.md)
- [height, weight and body shape](pes-re-physique.md)
- [the 21 playing styles and what each changes](pes-re-playing-styles.md)
- [players PES treats specially by their number](pes-re-special-players-decode.md)
- [those special cases, first list](pes-re-special-players.md)
- [where playing styles are read](pes-re-style-census.md)
- [what playing styles change](pes-re-style-effects.md)
- [when a playing style switches back](pes-re-style-reverter.md)

## Animation

Every movement is a recorded motion. PES picks one from its tables by the kind of action and the angle, blends it into the last one over a fraction of a
second, and moves the player with it. Hands follow their own timeline.

Read first: [which motions there are and how one is chosen](pes-re-animselect.md), [blending](pes-re-anim-blend.md).

Reports:

- [how motions are blended into one another, their speed and movement](pes-re-anim-blend.md)
- [open points of choosing motions, closed](pes-re-anim-select-2.md)
- [how the AI picks running and action motions](pes-re-anim-select.md)
- [which motions there are and how one is chosen and played](pes-re-animselect.md)
- [which turning motion fits the angle a man has to make](pes-re-body-bucket.md)
- [a second chain that picks motions](pes-re-chainx-select.md)
- [gaps in animation and movement](pes-re-gaps-anime.md)
- [the frame of a motion at which the ball is touched](pes-re-hitdata-frame.md)
- [how PES looks up the touch data of a motion](pes-re-hitdata-index.md)
- [how a running motion is tracked, and who holds the ball](pes-re-motion-handle.md)
- [special run-ups at free kicks and penalties by player](pes-re-motion-remap.md)
- [a step inside an action](pes-re-motion-substate.md)
- [which motion turns a running man](pes-re-runturn-picks.md)
- [the speeds that pick a motion](pes-re-speed-inputs.md)
- [step rate and foot placement](pes-re-step-rate.md)

## Goal scenes, cutscenes and replays

Goal celebrations, entrances and the like are scenes built from tables: a player's signature celebration if he has one, else a random one that does not repeat
the last. Each cut has its own camera. Replays are played from recorded positions.

Read first: [cutscenes and replays](pes-re-cutscenes.md).

Reports:

- [scene functions that change the game: how to run them](pes-re-cutscene-impure.md)
- [what the scene functions are and where the scene data lives](pes-re-cutscene-roles.md)
- [which player stands in which place of a scene](pes-re-cutscene-slots.md)
- [recordings taken during scenes](pes-re-cutscene-snap.md)
- [goal scenes and other cutscenes: files, choice, replays](pes-re-cutscenes.md)
- [the file format of a scene's cut](pes-re-fdc-format.md)
- [the engine services scenes and presentation need](pes-re-fox-cutscene.md)
- [where a goal scene is placed](pes-re-goal-anchor-feed.md)
- [how a scene is created](pes-re-scene-birth.md)
- [which entrance and in-match scene PES picks](pes-re-scene-choice.md)

## Cameras

The match camera follows a target on the pitch, set up by the camera settings; at a free kick or penalty it goes behind the taker and back.

Read first: [the live match camera](pes-re-camera-live.md), [camera values (atlas)](../atlas/cameraInplay.md), [how the port frames the camera](../ports/pes-port-MatchCamera.md).

Reports:

- [the live match camera, observed while running](pes-re-camera-live.md)
- [how a goal scene file becomes the camera's position](pes-re-camera-pose.md)
- [the camera settings of the options menu](pes-re-camera-settings.md)
- [what the match camera looks at](pes-re-camera-target.md)
- [stadium, pitch, crowd and the match camera](pes-re-stadium-camera.md)
- [what the stadium's big screens show, and when](pes-re-stadium-screens.md)

## Sound and crowd

The crowd is many figures with their own movements (sitting, clapping, angry, celebrating) and a sound bed and chants that react to the game. Ball
and body sounds are triggered by what happens on the pitch.

Read first: [match sound and the crowd](pes-re-audio.md), [the crowd in the port](../ports/pes-port-MatchAudience.md), [sound in the port](../ports/pes-port-MatchAudio.md).

Reports:

- [match sound and the crowd: what there is and what triggers it](pes-re-audio.md)
- [the crowd's levels of detail by distance](pes-re-crowd-lod.md)

## Stadium, pitch, grass, light and weather

Each stadium has its own light, with settings for day and night, summer and winter, and fine or rainy weather; the sun stands where the date and the place put
it. Rain darkens and glosses the ground, falls across the picture and leaves puddles. The grass is a pitch surface with blades on top.

Read first: [light, weather and picture processing](pes-re-lighting.md), [pitch, grass and lines](pes-re-pitch-grass.md), [the render reports](../render/README.md).

Reports:

- [cloth: nets, flags, banners](pes-re-cloth-nets.md)
- [particles, weather effects and picture effects](pes-re-effects-particles.md)
- [brightness compared on one shot](pes-re-exposure-same-shot.md)
- [match lighting, sky, weather and picture processing](pes-re-lighting.md)
- [pitch grass, lines and mowing: corrections](pes-re-pitch-b4-corrections.md)
- [the pitch, its grass and lines](pes-re-pitch-grass.md)
- [the people round the pitch and the fans' banners](pes-re-pitch-people.md)
- [cloth and effects in the stadium: open points](pes-re-stadium-cloth-vfx-opens.md)
- [cloth and effects in the stadium](pes-re-stadium-cloth-vfx.md)
- [the stadium's precomputed light](pes-re-stadium-light.md)
- [stadiums of PES 2015 to 2017](pes-old-stadium.md)
- [one texture on the pitch](pes-re-unbound-texture.md)

## Players' looks: kits, faces and shading

A player is put together from his kit, his boots and gloves, a face pack or a face made in the editor, his numbers and name, and his body shape.

Read first: [how a kit is put together](pes-kit-assembly.md), [faces](pes-re-face.md), [shading](pes-re-shaders.md).

Reports:

- [how a kit is put together: shirts, shorts, textures, boots, gloves, skin, the save file](pes-kit-assembly.md)
- [how PES 2017 puts a man together: its XML files, face folders, the FPC method](pes-old-looks.md)
- [does PES draw one keeper glove solid?](pes-re-KeeperGlove.md)
- [the face bones, expressions and edited faces](pes-re-face-rig.md)
- [how a player's head is made: real face packs and editor faces](pes-re-face.md)
- [gloves that replace the hands](pes-re-glove-hands.md)
- [a keeper glove that renders hollow](pes-re-glove-keeper-2.md)
- [keeper gloves and the whole-body glove](pes-re-glove-keeper.md)
- [numbers and names drawn onto the shirt, pixel by pixel](pes-re-marking-pixels.md)
- [numbers, names, armband, badges, keeper and referee kits](pes-re-markings.md)
- [how players and their kits are shaded](pes-re-shaders.md)
- [the material values of kits at run time](pes-re-uniform-params.md)
- [whole-body kits (mascot-like outfits)](pes-re-whole-body-uniform.md)

## Menus and screens

PES's menus and on-screen displays are described in its own files, which say which screen leads to which and what each shows.

Read first: [the screens during and after a match](pes-re-match-report.md), [the game plan](pes-re-game-plan.md), [before a match](pes-re-prematch-menu.md).

Reports:

- [the game plan screens: films, texts and values](pes-re-game-plan.md)
- [the on-screen elements of a match](pes-re-hud-ui.md)
- [real PES: weather pictures and menu screens](pes-re-live-captures.md)
- [the screens during and after a match: statistics, menus](pes-re-match-report.md)
- [the pause's Replay: opening, steering and leaving it, and what is open](pes-re-match-replay.md)
- [the menus before a match](pes-re-prematch-menu.md)

## Tuning values

PES's tuning files (dt18) hold values that modders change. The [atlas](../atlas/README.md) says for every one of them what it changes in a match, and
many turn out to be read by nothing.

Read first: [the atlas](../atlas/README.md).

Reports:

- [the team tuning file and one team setting](pes-re-constant-team.md)

## File formats

How PES stores textures and stadium scenes on disk. Kits, faces and cutscenes are covered in the subjects above.

Reports:

- [the fox2 data file format](pes-re-fox2-format.md)
- [what stadium scene files hold](pes-re-fox2-stadium.md)
- [the ftex texture format, with a census of all textures](pes-re-ftex.md)

## PES's memory

Working notes on how PES keeps its data and in which order it updates a match. They are needed to port PES, not to understand the football.

- [inputs of the player's reaction delay](pes-re-27a0-inputs.md)
- [which values the AI reads for runs without the ball](pes-re-OffBallSelectors-inventory.md)
- [one detail of the target man's run](pes-re-OffBallSelectors-postplay-xmm0.md)
- [how PES advances a match frame by frame](pes-re-advance.md)
- [the stored path of the ball and a player flag](pes-re-ball-track.md)
- [parts of the team update not yet read](pes-re-blocked-slices.md)
- [how the movement machine reads the AI's decision](pes-re-decision-read.md)
- [the team's order word and the counter target](pes-re-directive.md)
- [the table of pitch measures](pes-re-fieldinfo-consolidation.md)
- [inventory of the game's memory: further areas](pes-re-foundation-areas.md)
- [inventory: match and ball](pes-re-foundation-matchball.md)
- [inventory: teams and players](pes-re-foundation-teamplayer.md)
- [inventory: checked again](pes-re-foundation-verify.md)
- [inventory: widened](pes-re-foundation-widen.md)
- [inventory of the game's memory structures and what depends on what](pes-re-foundation.md)
- [timing of one frame, the clock on screen](pes-re-gaps-a2.md)
- [who writes the match state, and in which order](pes-re-gaps-match.md)
- [the tables behind what the AI thinks it sees](pes-re-image-rows.md)
- [the order of a match step](pes-re-integration.md)
- [left-over points](pes-re-leftovers.md)
- [live values of match and ball](pes-re-live-matchball.md)
- [live values of teams and players](pes-re-live-teamplayer.md)
- [the live list of players and the frame advance](pes-re-liveroster.md)
- [how PES builds a match's data](pes-re-match-setup.md)
- [last left-over points](pes-re-misc-leftovers.md)
- [camera sampling and sanction inputs](pes-re-open-decodes.md)
- [open points of the old simulation's switch](pes-re-open-items.md)
- [the record of one player on the pitch](pes-re-player-record.md)
- [team data published to players: the writers](pes-re-publisher-link.md)
- [team data published to players](pes-re-publisher.md)
- [numbers that name records](pes-re-record-ids.md)
- [record layouts for four chains of functions](pes-re-record-layouts-chains.md)
- [record layouts of the AI](pes-re-record-layouts.md)
- [real records and who writes them each frame](pes-re-records.md)
- [one table and who writes it](pes-re-s1-writer.md)
- [the nearest-players list](pes-re-s4.md)
- [records of one frame step](pes-re-s7-records.md)
- [parts of the team update not yet ported](pes-re-slice-survey.md)
- [small parts of the team update](pes-re-small-decodes.md)
- [team update: details of two steps](pes-re-t3-interiors.md)
- [team update: three steps](pes-re-t3.md)
- [helpers of the team update](pes-re-team-helpers.md)
- [the order of one team's update](pes-re-team-layer.md)
- [open points of that order](pes-re-team-layer2.md)
- [one team mode and two related values](pes-re-team-mode.md)
- [the records a team's update reads](pes-re-team-state-map.md)
- [a team status value](pes-re-team-status.md)
- [the end of the team update](pes-re-team-tails.md)
- [steps of the team update still to read](pes-re-team-tickets.md)
- [team values read while running](pes-re-teamctx.md)
- [the order in which teams and players are updated](pes-re-teamorder.md)
- [the team update and the nearest-players lists](pes-re-teamtick.md)
- [match set-up and the order of a frame](pes-re-tick-order.md)
- [team update step by step, part 1](pes-re-tick-steps.md)
- [team update step by step, part 2](pes-re-tick-steps2.md)
- [team update step by step, part 3](pes-re-tick-steps3.md)
- [one kind of record](pes-re-type13.md)

## How PES was read

Tools, snapshots of the running game, emulation, its copy protection and its random numbers.

- [audit of a piece of the program's start-up](pes-audit-BootDispatch.md)
- [claims of the PES community, checked](pes-re-community-qa.md)
- [which code of PES is never used](pes-re-dead-code.md)
- [comparing functions with PES's own in an emulator](pes-re-diff-harness.md)
- [finding who writes the nearest-players lists](pes-re-emuwatch.md)
- [survey of the engine's own functions](pes-re-fox-layer.md)
- [how the engine finds its parts](pes-re-fox-registry.md)
- [calls into Windows that scenes need](pes-re-import-slots.md)
- [functions that change the game: a sample](pes-re-impure-map.md)
- [why test runs of those functions cover little](pes-re-impure-state.md)
- [calls and switches the program makes indirectly](pes-re-indirect.md)
- [a live session: one screen setting and a capture script](pes-re-live-session.md)
- [live reads of pressing and run timers](pes-re-livepoke.md)
- [the fields of the first translated AI functions](pes-re-pilot-map.md)
- [the copy protection of the program and how it was read around](pes-re-protection.md)
- [running a PES frame in an emulator](pes-re-pump.md)
- [taking a snapshot of PES at a chosen function](pes-re-rendezvous.md)
- [replaying such a snapshot](pes-re-rendezvous2.md)
- [which system draws from which random number source](pes-re-rng-slots.md)
- [PES's random numbers and how to fix a seed](pes-re-rng.md)
- [the tools used to read the program](pes-re-tooling-ghidra.md)

## History: the earlier simulation

Before PES's own match ran here, the project had its own simulation and ported PES behaviour into it. These reports and audits are about that
port.

- [generated table of which match functions were known and ported](LEDGER.md)
- [which further decisions of the man on the ball could be ported](pes-carrier-A4Cont.md)
- [dribbling in the old simulation: state of one branch](pes-re-Dribble.md)
- [state of the work on off-the-ball runs](pes-re-OffBallSelectors.md)
- [why men near the ball could not trap it in the old simulation](pes-re-approach.md)
- [porting the bounce into the old simulation](pes-re-ball-contact-port.md)
- [that decision layer in the old simulation](pes-re-carrier-port.md)
- [porting the single decisions](pes-re-carrier-units-port.md)
- [player contact in the old simulation](pes-re-contact-port.md)
- [audit of earlier reading of the program](pes-re-crawl-audit.md)
- [functions an earlier pass had missed](pes-re-crawl-gap.md)
- [the engaging defender in the old simulation](pes-re-defender-decisions-port.md)
- [defensive shape in the old simulation](pes-re-defensive-shape-port.md)
- [the dodge in the old simulation](pes-re-dodge-port.md)
- [open points of switching the old simulation over](pes-re-integration-open.md)
- [the goalkeeper in the old simulation, second round](pes-re-keeper-port-2.md)
- [the goalkeeper in the old simulation](pes-re-keeper-port.md)
- [kick errors in the old simulation](pes-re-kick-accuracy-port.md)
- [why a presser stopped short of the ball in the old simulation](pes-re-move-gate.md)
- [off-the-ball runs in the old simulation](pes-re-off-ball-port.md)
- [offside in the old simulation](pes-re-offside-port.md)
- [audit of the old port, round 2](pes-re-port-audit-2.md)
- [audit of the old port, round 3](pes-re-port-audit-3.md)
- [audit of the old port, round 5](pes-re-port-audit-5.md)
- [audit of the old port, round 6](pes-re-port-audit-6.md)
- [audit of the old port, round 7](pes-re-port-audit-7.md)
- [audit of the old port, round 8](pes-re-port-audit-8.md)
- [audit of the old port, round 1](pes-re-port-audit.md)
- [which decisions of the old simulation were still its own](pes-re-portmap-ai.md)
- [which physics and motion of the old simulation were still its own](pes-re-portmap-motion.md)
- [a check on poses in the old simulation](pes-re-pose-veto.md)
- [porting the press into the old simulation](pes-re-press-layer-port.md)
- [receiving in the old simulation](pes-re-receiving-port.md)
- [a limit on restart delays in the old simulation](pes-re-restart-watch.md)
- [set pieces in the old simulation](pes-re-setpiece-port.md)
- [a crash in the shoot-out of the old build](pes-re-shootout-stale-object.md)
- [a shoot-out result in the old simulation](pes-re-shootout-verdict-mismatch.md)
- [PES motions for the old simulation's actions](pes-re-sim-motion-mapping.md)
- [team moves in the old simulation](pes-re-team-concepts-port.md)
- [a restart that froze in the old simulation](pes-re-touchline-restart-stall.md)
