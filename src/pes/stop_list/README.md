# The run stop rule's last list

[run_stop](../run_stop/README.md) ends with a list of PES's rules, each of which alone ends a run. All of them are written here by hand, in the order the list asks them. Each takes the match's AI and the man and answers yes (his run is over) or no
(the list goes on); none writes anything.

Verdicts: conditions and numbers are **CONFIRMED** (read from the code and compared with PES call by call). What a rule is *for* is **INF**. The
questions they still ask of PES's functions are named in `rules.hpp`; what some of those mean is **OPEN**.

| rule | the run is over when | VA |
|---|---|---|
| men are missing for the cross | he may go for a cross, his side is about to cross and it is open to him, and fewer men go for it than wanted (those with the order to, and the three first of PES's ranking within the goal area's width who can take part), or one with the order waits on him; never for a chance run of order kind 10 | `0x140694320` |
| straight beyond the ball | two seconds into the run, not busy, order not of kind 1, he lies within 22° of the way his side attacks as seen from the ball and no more than 3 m short of the line (more than 4° off: only with an opponent about the place he makes for or towards it); and then he is more than 8 m along from the ball with an opponent within 3 m of the ball goalward, or 15 m or more along with the nearest opponent within 5 m and `0x140695110` saying no (OPEN) | `0x14068EFC0` |
| the man on the ball looks elsewhere | a second into the run, think state not 9, he lies within 22° of his team's way as seen from the ball, 8.5 m or more along from it, no more than 0.8 m short of the offside line, an opponent within 4 m; and nobody of his side is on the ball, or that man is kicking, or both faces and moves 40° or more off the line from the ball to him | `0x14068E900` |
| an opponent runs with him | 14 m ahead of the ball, running and heading within 22° of his team's way, the nearest opponent goalward of him or level, at least 0.5 m along and at most 2 m across, running that way too, as fast or faster or no more than 10 km/h slower | `0x14068EC50` |
| another is the nearer choice | the man on the ball has turned 90° from him and 100° from the way of attack, has an opponent in the 100°, 5 m cone that way, and another team-mate stands within 10 m and 45° of his facing | `0x14068D920` |
| a team-mate crowds him | PES's first pitch area answers 0 where he stands, an opponent within 7.5 m, the ball nearer than 20 m, he no more than 7 m short of the offside line, think state 2, and a team-mate who can take part within 12 m | `0x14068B1A0` |
| next to the ball out wide | the ball 44 m or more from halfway, he within 6 m along and 7 m across of it, outside the goal area's width and 1.5 m or more past the penalty mark | `0x14068B070` |
| the pass goes away across | nobody has the ball after a pass or shot, where his motion takes him is 4 m or more off, his way goes 75° or more off his team's way and the ball's 45° to 135° off on the other side, and the ball is still less than 6.5 m across from its place or has that place on the other side of him | `0x140692C50` |
| the ball is level with him | both in the crossing area and within 12 m, the ball past the box line, he no more than 3 m ahead of it, and the ball at the byline or past the penalty mark | `0x14068B920` |
| in the way to goal | the man on the ball is within 11 m of him, the ball within 32 m of their goal's middle, that middle within 47° of the team's way and no opponent in his 50°, 4.5 m cone towards it, and he lies, seen from the ball, between the middle and a post; not while busy at his place, more than 13 m from the ball with no opponent within 5 m, or running off (unless the man on the ball heads 15° or more off the way to the same side) | `0x140691EF0` |
| the way from the ball is shut | not busy, 13 m or more across from the ball, no more than 5 m inside the box's width or 10 m short of its line; and nobody of his side is on the ball, or that man is turned 55° or more from him and no more than 135° off the team's way, with his formation place inside the goal area's width, within 12 m across of the ball and over 3 m ahead of it, an opponent within 14 m of him and one in the 80° cone from that man towards him (to 5 m beyond him) | `0x140692FE0` |
| wide of a ball in the middle | the ball inside the goal area's width and past the box line, he as wide as the box or wider and 17 m or more across from it (down to 10 m as he nears their goal line: from the box line to the penalty mark) | `0x140690B90` |
| wrong side for the cross | the ball past the penalty mark and he past the box line; on the ball's side, inside the ball yet wider than the goal area, within 14 m of it across, one of the two at most 3 m short of the goal area's line. Or on the ball's side, 10 m or more across from it, unless (short of the mark, 8 m or more behind the ball, heading inside the goal area's width under 22 m from the ball across) or (inside the box's width, under 20 m from it across) | `0x140690630` |
| his place is wider than the ball | the ball past the penalty mark and at most 1 m inside the goal area's width or wider, he on its side and no wider than the box, the place found for him on that side too, at least 3 m outside the goal area's width, with neither the ball nor he wider than it | `0x140690400` |
| standing in cover | think state not 0x13, 1.8 s into the run, at most 2 m short of the box line, not busy, slower than 90% of 100 m in 22.5 s, within 20 m of the ball, and an opponent no farther across from the ball than he is has him within 3.5 m in the half circle towards the team's way | `0x140690CF0` |
| open for the square pass | past the box line, at most 2 m outside the posts, running with the team's way at pace; his side's man has the ball within 3 m, he is 5 m or more across from it, within 20 m, at most 1 m ahead of it, the ball at most 2.5 m short of the penalty mark; the nearest opponent goalward of him (70°) and, unless clear of him, running the same way at pace; and neither the lane from the ball nor the 3 m beside him towards the ball has an opponent in it without that nearest one being in it | `0x140694650` |
| covered ahead of the ball | 1.2 s into the run, at most 3.5 m short of the line, order not of kind 0x12, if less than 3 m wider than the box (or narrower) also at most 4 m from the ball across, at most 1 m inside the box's width and with no place over 4 m away towards the middle, 8 m or more ahead of the ball within 36° of the way, the nearest opponent within 8 m goalward of him and not farther across on the ball's same side, the way from where he will be in half a second to his place within 45° of the team's way or the place within 5 m across of that opponent, and `0x140695110` saying no (OPEN) | `0x140693A20` |
| waited behind a shut way | a ball to him would be cut off, 2.2 s into the run, at most 2.5 m short of the line, ThinkGoing under 2 or his body's motion 3, 17 m or more from the ball, at most 2 m inside the box's width, 10 m or more ahead of the ball, the nearest opponent within 8 m goalward of him and not farther across on the ball's same side, and `0x140695110` saying no | `0x140693730` |
| out wide when the ball is reached | nobody has the ball, his side has a man for it, the ball past the penalty mark, and by the time that man can be at it he will be at most 2 m inside the goal area's width or wider, on the ball's side and at most 0.5 m behind it; he is now 4 m or more from the middle | `0x14068B6E0` |
| another has the counter | `0x14068CB80` says so (INF); or, 2.2 s into the run and less than 17 m short of the offside line: a team-mate well ahead of him is within 8.5 m across of the place found for him; or else, unless his planned place is wider than the goal area, he is more than 5 m inside the box's width, or he is inside it, within 20 m of the ball across and at most 5 m short of the line: the first team-mate on his side, where he is heading, at least as wide with a planned place at least as wide as his, is at most 8 m short of the offside line | `0x14068C680` |
| the man on the ball sprints away from him | a ball to him would be cut off, the man on the ball is 17 m or more across from him, moves 2 m or more off, facing 145° or more and going 125° or more away from him, at 32.7 km/h or more, 100° or more off the team's way; and he is 9 m or more from the ball along the pitch | `0x14068E660` |
| waited too long shut off | a ball to him would be cut off, 3 s into the run, within 45° of the team's way as seen from the ball, running and making for a point 95° or more off it, at most 0.2 m short of the offside line, and over 37 m from the ball, or 20 m or more from it with nobody of his side on it or that man facing 65° or more away from him | `0x14068B440` |
| too far from the ball | never on a PES pitch: PES compares his distance in metres with 38 squared | `0x14068C050` |
| no cross can reach him | the coach has no word for him, he is wide of the goal area (3.5 m), past a line 1 m short of the penalty mark, at most 5 m short of the offside line, no wider than the ball and on its side, his side about to cross; and he and the ball are at most 2.5 m short of the goal area's line, or he is past 40% of the way from the mark to it and an opponent other than the goalkeeper can cut a 75 km/h ball to him | `0x140693340` |
| running wide of the box | the ball at most 5 m short of the box line, his motion takes him to within 3 to 6 m of the box's side edge or wider (more the deeper the ball), and he is 18 m or more across from the ball | `0x140692EA0` |
| tiki-taka calls him back | his side plays that tactic (`0x140A63950` with 6, INF), its man on the ball faces 90° or more away from him, and he is 24 to 32 m from the ball | `0x140694BC0` |
| the second-line run is spent | 1 s into a second-line run (unless `0x140A50250` counts above 0 and `0x140A64030` says yes, OPEN); more than 8 m ahead of the ball and making for a point within 45° of the line from the ball to him; or more than 13 m ahead of it, 5 m or more short of the offside line, with an opponent in the 70°, 20 m or the 170°, 2.5 m cone towards the team's way | `0x140691A80` |
| the second-line run is past the line | on a second-line run of order kind 8: the ball less than 10 m short of the other side's line and he more than 90° off the team's way as seen from it; or 0.7 s into the run, at most 8.5 m short of the offside line, and `0x140A4EAF0` finds somebody in the 30°, 20 m cone towards the next point of his way | `0x140691D10` |
| not needed for the cross | `0x1405A5FF0` allows it, the coach's word is not 0x0E, he is on the ball's side, 5 m or more inside the box's width or narrower, not going inwards by more than 4 m, 15 m past halfway, the man on the ball of a side about to cross, the ball less than 10 m short of the box line, and no opponent in that man's 90°, 40 m cone towards the team's way | `0x14068FA10` |
| no cross is coming | the ball at the byline, he at most 1 m short of the box line and 2 m or more outside the goal area's width without heading inside it (held to the run: also wider than the box, at most 7 m ahead of the ball and within 12 m of it); then within 3 m across of the ball, wider than it, the ball near or inside the box's width, past the mark, his to reach within 60 frames, or nobody for it; else unless a near opponent marks the man the ball is for, that man is not well behind him, no opponent stands in his 50° cone and a team-mate on his side of the ball goes for the cross or stands before goal | `0x14068D0B0` |
| another chance runner has it | he is on a chance run of order kind 2, no wider than where his motion takes him, that as wide as the box; and a team-mate on that side, as wide as the box, within 15 m across of there and less than 12 m short of the offside line, is outside his 50°, 50 m cone towards the team's way | `0x140691300` |
| the chance run is too late | 0.6 s into a chance run, less than 7 m short of the offside line (with a man on the ball less than 3 m), 22 m or more from the ball, the ball less than 16 m (20 m) short of the other side's line; and he is past the offside line, or `0x140594A10` says yes and `0x140695110` no (OPEN) | `0x140690960` |
| he is there before the pass | the last event a pass or shot, he not the man `0x140A62E40` names, another of his side on the ball, think state not 2 or 0x13, less than 4 m and more than 1.2 m short of the offside line, an opponent within 5 m, and the pass has at least the frames he needs to his place and 0.15 s more | `0x14068AEB0` |
| another serves as well | a team-mate ahead of him (not the man on the ball), able to take part, with both in positions 3 or 4, or within 5 m, or on the way his motion takes him with him behind the team-mate or beside him | `0x140691660` |
| another chance run holds it | his motion takes him to the ball's side, no wider than the ball, and another of his side is on a chance run of order kind 0x10 | `0x14068FD90` |
| another chance run is nearer | of the first other chance runner whose think state is 0x19: he is on the same side of the ball across as where the man's motion takes him, and that place is no farther from the ball across than he is | `0x14068FF00` |
| his place is off the cross | his side has a man on the ball, the ball is wide of the box's width, he on its side and no wider, (5 m or more ahead of it: the ball no 10 m short of the other side's line), his place wider than the goal area's width and 0.8 m (the box's, with the ball 12 m or more short of the box line), and `0x140694EE0` says yes (OPEN) | `0x14068AC40` |
| no angle to be found | think state 1 or 0x12, 1 s in, the ball no farther forward than he is, and neither his place nor ten points towards where his motion takes him (0 to 45 m) lie in the analysis's arcs as seen from the ball | `0x1406900A0` |
| covered out wide | think state not 0x13, past the penalty mark, 1.5 m or more outside the posts, no nearer the middle than the ball and 6 m or more across from it, and an opponent no farther across from the ball than he is comes before the first opponent less far forward than he is | `0x140693EF0` |
| a team-mate stands between | think state not 5 or 0x19, not ahead of the ball, his path goes on past it, and a team-mate behind the ball who can take part is no farther than he is from where the path crosses the line through the ball | `0x14068C1A0` |
| he is in the same channel as the ball | the ball past the penalty mark, inside the box's width and outside the goal area's; and where he will be in 0.3 s (on the ball's side), or else the place found for him, is so too | `0x14068D730` |
| his place is across the goal | the ball past the penalty mark, his place on the other side of the pitch, outside the goal area's width and 8 m or more across from the ball | `0x14068FC70` |
| the overlap takes the room | his place no more than 2 m inside the box's width, he at the ball within 20 frames by the team's table, and the first overlapping team-mate on that side is within 6 m along, or less than 7 m short of the offside line, or else less than 10 m short of the box line | `0x14068CDE0` |
| too far beyond the ball | 0.3 s in, past the box line, not busy, more than 3 m ahead of the ball, 12 m or more from it, less than 1 m short of the offside line | `0x14068CC40` |
| another has just played it | nobody has the ball, the last event a pass or shot at most 2 ticks old, for a man of his side who is not engaged (`0x1408C75C0`, OPEN) by one of his side who is; and he is 22 m or more from the ball, or else 12 m or more, no nearer the offside line than 6.5 m short of it, at the ball within 60 frames and with an opponent in his 80°, 30 m cone towards the team's way | `0x14068BAA0` |
| the run to the back post is over | think state 0x19 and order kind 0x16: 3 s in, or less than 5.5 m or more than 23 m from the ball, or more than 15 m across from it, or ahead of it, or more than 70° off the way as seen from him towards it, or nobody the ball is for, or that man faces more than 90° away | `0x1406910C0` |

In "standing in cover" PES asks for an opponent in a 200° cone and drops the answer; the question stays. In "covered out wide" the ranking is the other side's, and in "a team-mate stands between" PES goes over the man's own path again for
each team-mate. One thing PES does that reads wrong and is kept as it behaves: in "straight beyond the ball" it compares the signs of two angles that are the same
angle, so the comparison always holds; it is left out here. "In the way to goal" compares bearings as plain numbers, with no care for the step from
360° to 0°. "An opponent runs with him" asks whether the ball is within 12 m after it has asked him to be 14 m ahead of it; the question stays.

## Proof

### The first ten

Against PES's translated functions, commit `a8da49a46` (later commits change only words and names).

- `pes_match_check`, 0 differ in all ten: 711-701 seed 5 (13,217 calls), 701-702 seed 3 (12,604), 702-732 seed 7 with `--freehand 1` (10,569) at
  `--level 5`, and 701-702 seed 3 at `--level 2` (13,236). At `--level 0` no run asked them.
- Made-up situations (a harness, not kept in the tree): 52,500 calls over one match, 0 differ. PES's yes/no questions were faked there with drawn
  answers, both sides asked the same fake, and what they asked with which arguments agreed in every call. Every one of the ten answered both ways.
- Every line of the module ran in a comparison (gcov). A few one-sided conditions remain, one of them unreachable: "14 m ahead of the ball" already
  means "12 m from it".
- Whole matches in every byte of every frame, `pes_match` with these ten against the same tree with PES's own: 711-701 seed 5 (35,772 frames) and
  701-702 seed 3 (62,397), `--level 5`. Only the frame's computing time (`+0x2115c`) and the commit in `MatchDebug` differ.
- `tools/dev/translate/check_calls.py`: no call of this module or of run_stop leaves an argument out.

### The second ten

Against PES's translated functions, the code of commit `2d8e2785b`, with stock game values.

- `pes_match_check`, 0 differ in all ten: 711-701 seed 5, 701-702 seed 3 and 702-732 seed 7 with `--freehand 1` at `--level 5`, 701-702 seed 3 at
  `--level 2`, and 711-701 seed 5 at `--level 0`.
- Made-up situations (a harness, not kept in the tree): 90,000 calls, 0 differ, and the questions faked there were asked alike in every call. Every
  one of the ten answered both ways (the rarest yes 14 times).
- Every line of `ahead.cpp`, `shut.cpp` and `wide.cpp` ran in a comparison, and every branch (gcov).
- Whole matches in every byte of every frame, `pes_match` with all twenty against the same tree with PES's own: 711-701 seed 5 (45,727 frames) and
  701-702 seed 3 (38,821), `--level 5`. Only the frame's computing time (`+0x2115c`) and the commit in `MatchDebug` differ.
- `tools/dev/translate/check_calls.py`: 0 calls with an argument missing.

### The third ten

Against PES's translated functions, the code of commit `4425a7b31` with `origin/main` of 073f1f246 merged in, with stock game values.

- `pes_match_check`, 0 differ in all ten: 711-701 seed 5, 701-702 seed 3 and 702-732 seed 7 with `--freehand 1` at `--level 5`, 701-702 seed 3 at
  `--level 2`, and 711-701 seed 5 at `--level 0`.
- Made-up situations (a harness, not kept in the tree): 165,000 calls, 0 differ, and the questions faked there were asked alike in every call. Nine of
  the ten answered both ways; "too far from the ball" never says yes.
- The made-up situations found one wrong reading the matches had not: the analysis keeps the line at `+0x68` as a whole number, not a float.
- Every line of `spent.cpp` and `for_a_cross.cpp` ran in a comparison, and every branch (gcov).
- Whole matches in every byte of every frame, `pes_match` with all thirty against the same tree with PES's own: 711-701 seed 5 (45,727 frames) and
  701-702 seed 3 (38,821), `--level 5`. Only the frame's computing time (`+0x2115c`) and the commit in `MatchDebug` differ.
- `tools/dev/translate/check_calls.py`: 0 calls with an argument missing.

### The last sixteen

Against PES's translated functions, this commit's code, with stock game values.

- `pes_match_check`, 0 differ: 711-701 seed 5, 701-702 seed 3 and 702-732 seed 7 with `--freehand 1` at `--level 5`, 701-702 seed 3 at
  `--level 2`, and 711-701 seed 5 at `--level 0`.
- Made-up situations (a harness, not kept in the tree): 165,000 calls, 0 differ, and the questions faked there were asked alike in every call. All
  but one answered both ways there; "a team-mate stands between" said yes only in the match's own calls.
- The matches found one wrong reading ("too far beyond the ball" had its 12 m the wrong way round), the made-up situations another ("covered out
  wide" goes over the opponents, not the team-mates).
- Every line of `another.cpp`, `too_late.cpp` and `end.cpp` ran in a comparison (gcov).
- Whole matches in every byte of every frame, `pes_match` with the whole list against the same tree with PES's own: 711-701 seed 5 (45,727 frames)
  and 701-702 seed 3 (38,821), `--level 5`. Only the frame's computing time (`+0x2115c`) differs.
- `tools/dev/translate/check_calls.py`: 0 calls with an argument missing.
