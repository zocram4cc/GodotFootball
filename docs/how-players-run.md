# How players run without the ball

What PES 2021 does to start, choose and end a computer player's runs. Part of [how a computer player decides](how-players-decide.md). Numbers in metres,
seconds and degrees. **INF** inferred, **OPEN** not understood. *Unchecked*: written by hand from PES's program, not yet run beside PES's own function.

A man does not decide to run. His team's **run manager** looks at every kind of run in turn, asks which men may, what each run is worth and where it
goes, and hands the order to the best. Then the run is tested every time it is looked at, and most of the rules are reasons to end it.

## How many at once

Every other logic frame, for each team, the manager ([runs](../src/pes/runs/README.md), `0x140525530`) ends the runs that are over and lets each kind
pick its men. The kinds come in a fixed order and who comes first has the first choice: overlap, chance, counter, second line, line break, diagonal, ...

Limits:

- They come from the data file `selectorVision.o`, by the team's attack level; one level higher while the man on the ball is an active Classic No. 10.
- **Overlap:** none when all back; one without Attacking Full Backs when a grade of the man on the ball is low (which is OPEN); else one at level 1 and
  two above.
- **Post play:** one.
- **Tiki-Taka:** no second-line run, nobody pulling away, one chance run.
- **Match level:** chance and second-line runs from level 2, counter runs from level 3, diagonal runs from level 1.
- **Line breaks and pulling away never happen:** nobody is ever allowed to make them.

Which men go is the same rule for most kinds ([run_choice](../src/pes/run_choice/README.md)): everybody who may gets a place and a worth, and the men are
taken from the best down until the limit. A man in a one-two or pass-and-go is not given another run unless his style asks for it. Priorities by skills
and styles are a separate list (*unchecked*). A man who has run may not start a second-line run again for 2 s.

## The chance run: forward into space

[chance_run](../src/pes/chance_run/README.md), [chance_who](../src/pes/chance_who/README.md). PES's action `SPACE_RUN_CHANCE`, the commonest run.

**Who may.** The side has the ball with somebody able to pass it. Then, man by man:

1. What he is doing gives way to a run.
2. Certain searches take him at once: two named places, the wide ones, a first case of its own.
3. He is not held back by the team; with everybody back only side and attacking midfielders and forwards go.
4. **How far ahead of the ball he may be** (centre backs, defensive midfielders and Defensive Full-backs; usually nobody farther forward): 21 m (15 m
   with one coach tactic), 5 m more if he is close to the ball across the pitch, and more for a **good passer** on the ball, up to 18 m more (10 more
   with Weighted Pass).
5. Never more than 42 m from the ball across the pitch.
6. A man well down the queue needs an open way: facing it, an empty corridor of 80 by 30 m, or level with their line.

Special cases ([chance_who_search](../src/pes/chance_who_search/README.md) *unchecked*): a Prolific Winger by the touchline; the man the last touch was
for, for half a second; a man 1 to 7.5 m behind a carrier who has turned his way; a Goal Poacher while nobody has a ball sent 12 m forward. A Target Man
goes only near the ball, high up and ahead of it.

**Where.** A row of place-finders in a fixed order; the first that finds one wins. Among them:

- a place on the offside line: the most open of the lanes near him ([chance_worth](../src/pes/chance_worth/README.md) *unchecked*);
- one man at a time for the box, 2.5 m ahead of the ball and passer ([chance_worth](../src/pes/chance_worth/README.md));
- a run in behind a marker for a pass (same);
- with the ball in the middle or wide, places on their defensive line ([chance_way](../src/pes/chance_way/README.md),
  [chance_way_far](../src/pes/chance_way_far/README.md), both *unchecked*);
- from the middle to the far side ([far_side_run](../src/pes/far_side_run/README.md) *unchecked*), and into the room beside a mate
  ([run_beside](../src/pes/run_beside/README.md) *unchecked*);
- the general search for the best-scoring spot ([chance_main](../src/pes/chance_main/README.md) *unchecked*).

Smaller questions: [chance_asked](../src/pes/chance_asked/README.md) and [chance_record](../src/pes/chance_record/README.md) (*unchecked*).

**Which first.** A man with a place is worth 100 plus how far forward he is: **the most advanced man runs first.**

## The second-line run: arriving from behind

[second_line_run](../src/pes/second_line_run/README.md), its searches [second_line_search](../src/pes/second_line_search/README.md) *unchecked*.

- Not until the side has had the ball settled for 3 s, and not with the ball more than 5.5 m in our half (15.5 m for some carriers).
- **Only midfielders.** Never an Orchestrator; a Hole Player may go where others may not.
- Nobody if one of ours is already on one, five of ours are by the deeper line, or the carrier faces back behind our line.
- Not within 3 s of his last run past their line, not into a crowded corridor, not with a marker within 6 m who leaves his post.
- Worth: a measure by his rank, plus 14 for a playing style that suits the run.
- The place: where it must be by the box is checked by [box_arrival](../src/pes/box_arrival/README.md) *unchecked*.

## The counter run: on the break

[counter_run](../src/pes/counter_run/README.md), may-he rules [counter_may](../src/pes/counter_may/README.md) *unchecked*.

- Only while the team's counter switch is set; not the goalkeeper, a centre back or a full back.
- Too many setting off at once stops it: 2 at attack level 0 up to 6 at level 4.
- **A wait after winning the ball:** a third of a second for a low ability (which is OPEN), nothing at 99.
- **No two close together:** of two within 3 m along (up to 9 m at their line) and 12 m across, the one worth less is dropped.
- Worth: a measure by rank, 8 more for defenders and midfielders up to central midfield, times 1.3 with a suiting style, times 1.2 on the side the team
  attacks down.
- Two men can be named first and are taken whatever else says ([counter_named](../src/pes/counter_named/README.md)): the striker or winger nearest a free
  corner of their line in the first 3 s, or the one best placed down a free side.

## The diagonal run

[diagonal_run](../src/pes/diagonal_run/README.md), all *unchecked*: who may, where to, what it is worth, when it stops.

## The overlap

[overlap_run](../src/pes/overlap_run/README.md). **One man at a time**, the first who passes.

- Only a full back, side midfielder or winger.
- The man on the ball must be far enough up: never when all back; within 10 m of the box one level up; past halfway and near their line at the middle two;
  anywhere all forward.
- Within 28 m of him across (20 m for the False Full-backs man), outside the width of the box, nobody already where he would go, not two opponents goal
  side of him there.
- He goes inside rather than outside when the carrier is by the touchline with an opponent that way.
- He stops when the play dies, the ball is lost, the carrier turns away or goes at the box, he is 20 m ahead of him, or by the corner of the box with the
  ball wide.

## Showing for the ball: post play and support

**Post play** ([post_play_run](../src/pes/post_play_run/README.md)): a Fox in the Box or Post Player, as one of three: lay it off, cut-back, long ball.
The nearest man who passes goes. It ends after 3.5 s.

**Support** ([support](../src/pes/support/README.md)): one mate comes to help. He stands 5 m from the carrier, plus up to 3 m by Support Range, up to 7 m
the deeper the ball, up to 4 m with Build Up on Long Pass; one man asked to come close stands 10 m nearer (never under 4 m). Everybody else picks the
cheapest place near his own: near mates, near the carrier and near opponents cost more. The places others are judged at are
[support_place](../src/pes/support_place/README.md) *unchecked* (an opponent is taken 0.35 s ahead).

**One-two:** the man who passed runs on ([on the ball](how-players-decide.md#which-pass)).

## Crosses

**Who runs in** ([centering_get_choose](../src/pes/centering_get_choose/README.md), `CENTERING_GET`, set off by itself, not through the manager).
Up to four men, in the order of how free they are (6 m are taken off for each thing that counts for a man). Two are sent at once; a third waits until the
one behind him is known. Near or far post: only if no mate is better placed ([centering_who](../src/pes/centering_who/README.md) *unchecked*). Who is
good in the air, who goes in, whom it is meant for and where he meets it: [cross_men](../src/pes/cross_men/README.md) *unchecked*.

**He stops** ([centering_get_stop](../src/pes/centering_get_stop/README.md)) when the ball is lost, he has run a second and turned away from goal, he is
left at the back, or the corridor is crowded after 3 s.

**In front of goal** ([goal_get](../src/pes/goal_get/README.md), `GOAL_GET`). One man (up to two right after a cross is struck): the first of the three
best placed with 7 to 28 m of room, not between ball and posts, whose way suits the ball's. Inzaghi, or a man with the Lurker skill, goes first and alone
where the side's setting for him says so. It stops with an opponent within 7 m or when the ball is gone.

Further questions about the box, all *unchecked*: will the ball be in it ([box_ahead](../src/pes/box_ahead/README.md)), which man has the most room near
the penalty mark ([box_man](../src/pes/box_man/README.md)), which offered place to take ([box_point](../src/pes/box_point/README.md)), may a man run off
another in the box ([box_run](../src/pes/box_run/README.md)).

## What stops a run

Chance, counter, second-line and line-break runs share one test ([run_stop](../src/pes/run_stop/README.md), `0x140688C00`), after their own first checks
(a chance or counter run is kept at least 0.2 s, a second-line run at least 1 s). In order, the first line that holds decides:

1. **Over** if play is not open, his side has lost the ball, he has it or is taking a pass, or the keeper holds it.
2. Over if he is 2.5 m past the goal area's line.
3. A pass to him ends it at once; a through ball keeps him on for a third of a second.
4. **Goes on** while the man on the ball is about to play him, or has him as the target and is kicking.
5. Over if he is no longer needed, is farther than about 40 m from the ball, the pass falls short, or nearly any of these: offside by more than a small
   margin, down, turned away from by the carrier, or the pass to him would be cut out.
6. Then a list of PES's own rules, each of which alone ends it ([stop_list](../src/pes/stop_list/README.md)). In groups:

| the run ends when | examples |
|---|---|
| the carrier cannot or will not find him | he looks elsewhere, sprints away, or the way from the ball is shut |
| somebody else does the job | another man is nearer, has the counter, runs the same channel, or the overlap takes the room |
| he is covered | an opponent runs with him, stands goal side, or covers him out wide |
| the cross has moved on | no cross is coming or can reach him, wrong side, level with the ball, wide of a ball in the middle |
| the run is spent | a second-line run far ahead of the ball, a back-post run after 3 s, waited 3 s shut off |
| the coach's tactic | Tiki-Taka calls him back when the carrier turns his back 24 to 32 m away |

The questions the list asks are in [stop_first](../src/pes/stop_first/README.md) and [stop_second](../src/pes/stop_second/README.md), both
*unchecked*. One of them can never come true (see [what is odd](how-players-decide.md#odd-or-dead-in-pes-itself)).

## Open

- The kinds and flags of a chance run, and several place-finders of the chance and second-line runs.
- Which ability drives the counter run's and goal-get's waits.
- The coach's "tactic 1" that shortens runs, and the team flags that raise the counter limit.
