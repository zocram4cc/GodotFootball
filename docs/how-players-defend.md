# How players defend

What PES 2021 does with the computer's team while the other side has the ball. Part of [how a computer player decides](how-players-decide.md).
Numbers in metres, seconds and degrees. **INF** inferred, **OPEN** not understood. *Unchecked*: written by hand from PES's program, not yet run beside
PES's own function.

The order of things: the team draws three lines, gives each man a place in them, pairs men with opponents, sends one man (sometimes two) at the ball,
puts up to two more behind him, and asks each man at the ball whether to tackle. A man without an order marks his man, or goes to his place
([without_ball](../src/pes/without_ball/README.md)). He does not decide this himself.

## The three lines

### How high ([team_lines](../src/pes/team_lines/README.md))

1. The back line follows the ball. It is deepest 1 m inside its own box and highest 5 m inside its own half, and moves evenly between.
2. It keeps a set distance from the ball (a tuning value), unless an opponent on the ball turns away from the goal: from 65 degrees on the distance
   shrinks, and it is gone when he faces the other way.
3. The forwards stand one block length ahead, the midfield some percent of the way between.
4. A man covering behind his line takes the line down with him (the back line by 6 m at most). With too few midfielders back, the back line steps up.

The Defensive Line setting and the style move **the ball positions at which the line starts to move**, not the line itself. So they do nothing while the
ball is very deep or very far up.

| what | effect |
|---|---|
| attack level, normal | the back line 5 m deeper |
| attack level, the two defensive ones | 3.75 m deeper |
| attack level, attacking | not deeper: the step from normal to attacking lifts the whole line |
| Gegenpress | the deepest place of the line 5 m higher |
| All-out Defence | deeper and shorter; midfield at 40 percent of the way |
| Swarm the Box | midfield at 40 percent, may drop to 2 m from the back line |
| Compactness | shorter block with each step |
| levels 0 to 3 | block 10, 7.5, 5, 2.5 m longer |
| fluid formation | midfield up to 10 percent farther up |

At set pieces: at a throw-in the back line is 2 m ahead of its rearmost man (at least 10 m behind the spot); at a corner the midfield stands on the
penalty spot; at a free kick near the box the line falls to the goal area 0.8 s before the kick.

### Who stands where ([line_places](../src/pes/line_places/README.md))

- **The line waits for its men.** The back line is asked for at most 4 m behind where its men are on average, so it drops step by step. Only the ball can
  ask for more: the line always stands at least 6 m behind it (where a pass will be).
- **Back line:** flat. A full back of an attacking team goes up to 10 m farther as the ball gets 25 to 35 m ahead of the offside line.
- **Midfield:** the outer men in the middle of the band; with the ball out wide (10 to 22 m off the middle) the inner ones drop, the one next to the ball
  by half the way to the rear edge, the farthest most.
- **Forwards:** at the rear edge when all back, in the middle at normal, at the front when all forward. Of three, the outer ones stay back. One leads the
  line and is never deeper than the centre circle, unless the team is all back.
- **Deep Defensive Line:** up to 5 m deeper as the ball comes to the box and its carrier looks at goal (within 60 degrees; nothing from 120).
- **Frontline Pressure**, while its "line up" is on: the back line comes up 7 m.
- **Counter Target:** a forward leads the line; a defender or inner midfielder stands 10 m higher.

### How wide ([line_width](../src/pes/line_width/README.md))

The number of men in the line sets its width, not the formation as drawn. The line closes up as the ball comes near the back line, in full with the ball
at the own box. It moves over to the ball's side, keeping its width, so the far side opens. The forwards stand 7 m either side (more for more men).
Compactness narrows; attack level "all back" takes 6 m off each side (half that one level up); Swarm the Box lets the line reach the touchline on the
ball's side. Teams of levels 0 and 1 hardly close up.

## Who marks whom

Every frame a computer team without the ball pairs its men with theirs ([marking](../src/pes/marking/README.md), `0x140534A20`). The passes run in this
order, and a later one only places who is still free or still unmarked.

| | pass |
|---|---|
| 1 | which of ours may mark at all |
| 2 | the man on the ball gets somebody to face him; the team sheet's man-marks |
| 3 | how deep the back line stands |
| 4 | which of their men need a marker, the most advanced first |
| 5 | the men the plan sets to man marking take the nearest |
| 6 | at a corner or a free kick by our box: our best in the air against theirs |
| 7 | last time's marker keeps his man, or a nearer free one takes him over |
| 8 | everybody left gets the nearest of ours, who may be taken off another man |

- **May not mark:** the keeper, a man in the wall, one left up for the counter, one who covers the goal, one who is down.
- **Needs no marker:** a man farther than about 48 m across from the ball, a man well behind the back of the ball carrier while few press. A man marked
  before is held on to longer.
- **A change waits.** A man given a new opponent is told only after up to 60 frames. The better he plays with the captain, the shorter; above a fit of 50
  of 99 at once.
- **Nearest first.** A man with an opponent of his own leaves him only when the new one suits better, and then is not moved again for 0.1 s.
- The plan's man markers choose first, before anybody else is paired.

The questions inside the passes are *unchecked*: may he leave his man, may two swap, does an opponent need a marker
([marking_needs](../src/pes/marking_needs/README.md)), and which of two of ours is the better man for an opponent
([mark_whom](../src/pes/mark_whom/README.md)). So are following a run ([go_with_run](../src/pes/go_with_run/README.md): a runner less than 8 m ahead,
within 15 m of the men watched) and leaving a man for the ball ([may_leave_his_man](../src/pes/may_leave_his_man/README.md)).

## Where a marker stands

[mark_place](../src/pes/mark_place/README.md) finds the spot every frame.

- **He does not look every frame.** He looks at his man again every 1, 2, 4, 6 or 8 frames, the better he marks the oftener. A low team level adds up to
  60 frames. Between looks he goes by what he saw; a man out of his view is still looked at once a second.
- The man is taken where he will be in 0.2 s.
- **Room goal side:** 6 m upfield down to 2 m near our goal. Less for our last man on the line (0.8 m), more for a fast man making for goal (1 to 3 m),
  1.2 m when he is to be stuck to. Low levels add up to 4 m.
- A man in a line does not drop behind it: he stands where the way from the ball to his man crosses the line.
- The spot is blended with his place in the formation. How far he follows his man out of the formation is a share of 100: less for a crosser turned away,
  all at set pieces and crosses into our box, capped by the level (the depth, share and blend rules are *unchecked*).
- With the ball ours (only marks a set piece keeps) he stays 7 m off.

### At corners and free kicks

Our free men are ranked in the air (height, jump, heading), theirs too; those tight marking names count 100 more. Their named dangers go first, then best
against best. A marker stands 0.65 to 2.4 m goal side; at a corner nobody stands within 10 m of the kick.

## Who goes to the man on the ball

### The first man ([defender_press](../src/pes/defender_press/README.md))

The man who goes for the ball marks the carrier if he is within 8 m (10 m if he did before) and stands between him and our goal, or has the ball in
reach. Otherwise the marking finds somebody. Who marks the carrier gets the order to face him. For a team steered by hand the choice is in
[defender_search](../src/pes/defender_search/README.md) *unchecked*: a new man must be 1.5 m nearer than the one before.

### What he then does ([match_up](../src/pes/match_up/README.md))

Every time he thinks he either **stands off** or **goes at him**. The first rule that answers wins:

1. At level 0 he never presses.
2. A mate about to touch the ball, or another already going for it, holds him.
3. A carrier caught (ball within 3 m and a long touch still running, or down, hurt, beaten) is gone at.
4. A team at its most aggressive sends the five first of its list in the first 25 minutes of a half (15 of the second).
5. Clearly nearer the ball than the carrier: he goes (by 1 m; by 5 m with nobody on it).
6. Settings: Gegenpress goes; all out attack sends the first three; late and behind, or tight marking, a man out of the back line goes; a ball held 2 s
   within 3 m is gone at.
7. **The keeper with the ball is gone at, and a man shooting within 3 m.**
8. He goes if he gets to the ball clearly first once the carrier's touch is done, or the ball has run 1.5 m from the carrier.
9. Well off the line from ball to goal, he gets back onto it first.
10. **Otherwise he goes only if covered** by a mate goal side of the ball. If nobody is, he stands off.

### The second man

From level 3 only. One at most, and none while the keeper holds the ball or the ball is above 1.5 m.

| the moment | who comes |
|---|---|
| one of ours within 3 m of the carrier (5 m if he shoots), not in the back line | he |
| Gegenpress | the nearest from the line in front of the first man's |
| the carrier is shut in where Containment Area wants him | the nearest of midfield and attack, 100 degrees round from the first man |
| a forward pass has just come (2 s) | the nearest who may leave his man |
| otherwise, if help is wanted | the nearest from the line in front, 50 degrees round |

**Help is wanted** with Frontline Pressure and the ball in their half, the ball by our box, 4 s after losing the ball, with Tight Marking on the carrier,
when the team is most aggressive or late and behind, and at level 6. He must be past the carrier seen from the first man's side (the first stands in
front, the second comes from the back), within 10 m (13, 15 or 22 m the harder the team defends), and usually ends within 6 m (12 m at the most
aggressive). He leaves his own man only if that man is no danger, and goes on past 2 s only while the first man is within 5 m.

## Who covers ([defender_cover](../src/pes/defender_cover/README.md))

Behind the man at the carrier the team puts up to two more, the other corners of a triangle. Asked every fourth frame.

- **When:** the ball in our half, or not farther up than a line set by attack level and Defensive Line, and the man covered within 25 m of the ball. The
  attack level moves that line: −40 m, −30 m, 0, +20 m, +30 m from all back to all forward (all behind counts as normal).
- **Where:** measured from the deeper of ball and covered man, both 0.8 s ahead; within 20 m of our goal from the ball itself.
- If the first man is between ball and goal, the two stand wide. If he is beaten, they close up behind him.
- A place is left empty when the point it is measured from is more than 55 degrees round, seen from our goal, or a man's formation place already holds it.
- **Who:** the man whose formation place is nearest the spot. Running counts as free, standing costs him 15 m.
- A newly chosen man waits before he is told, as with marking, by how well he plays with the man he covers.

## Tackling ([defender_tackle](../src/pes/defender_tackle/README.md))

**No luck and no points.** A row of questions every frame; the first no ends it.

**Boldness** goes up with the Destroyer style, the most aggressive defending, Pressuring Aggressive, Tight Marking, being late and behind, and (for the
slide) under 30 percent stamina. A booked man has none.

**The standing tackle** needs all of these: he sees ball and carrier and the ball is within 2 m of the carrier; from behind only if he does not come
straight at his back (45 degrees; bolder 11, boldest any way); he presses, or is covered within 10 m, or the touch has just begun; before a pass or shot
his foot is at most 0.075 s late (bolder 0.1, boldest 0.125); no mate is at it; he cannot simply take the ball (1.75 m nearer to it than the carrier).

**The slide** needs all of these: team level 3 or more; he is one of our two nearest; he meets the ball within 4 m (plus 0.8 m a step of boldness), no
higher than 0.5 m; he is running at 22 km/h (boldest 11); in his own box only with the highest boldness; no mate slides and no opponent is in his path.

Helpers that answer for these rules (is the way free, where the ball will be met, does a slide catch the carrier from behind) are
[defender_search](../src/pes/defender_search/README.md) and [defender_reach](../src/pes/defender_reach/README.md), both *unchecked*.

## Open

- What some orders (delay, cut the pass course, run to the line) come from.
- What some of the marking's and the cover's team flags are.
- Why a man does not slide for 10 s after one kind of event of his own.
