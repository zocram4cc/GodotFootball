# The run stop rule's last list: the first ten

[run_stop](../run_stop/README.md) ends with a list of PES's rules, each of which alone ends a run. These ten are written here by hand, in the order the list asks them. Each takes the match's AI and the man and answers yes (his run is over) or no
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

One thing PES does that reads wrong and is kept as it behaves: in "straight beyond the ball" it compares the signs of two angles that are the same
angle, so the comparison always holds; it is left out here. "In the way to goal" compares bearings as plain numbers, with no care for the step from
360° to 0°. "An opponent runs with him" asks whether the ball is within 12 m after it has asked him to be 14 m ahead of it; the question stays.

## Proof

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
