# The run stop rule's last list: the first ten

[run_stop](../run_stop/README.md) ends with a list of PES's rules, each of which alone ends a run. These ten are written here by hand, in the order
the list asks them (the eleven-metre and twelve-metre distances are PES's). Each takes the match's AI and the man and answers whether his run is over;
none writes anything.

Verdicts: conditions and numbers are **CONFIRMED** (read from the code and compared with PES call by call). What a rule is *for* is **INF**. The
questions they still ask of PES's functions are named in `rules.hpp`; what some of those mean is **OPEN**.

| rule | the run is over when | VA |
|---|---|---|
| men are missing for the cross | his side is about to cross and he may go for it, but fewer men go for it than wanted (those with the order to, and the three first of PES's ranking within the goal area's width), or one of those told to go waits on him; never for a chance run of order kind 10 | `0x140694320` |
| straight beyond the ball | he is within 22° of the line from the ball to the goal, two seconds into the run, beyond the line; more than 4° off, only with an opponent near the place he makes for or in the way; then: 8 m along from the ball with an opponent about the ball, or 15 m with an opponent within 5 m | `0x14068EFC0` |
| the man on the ball looks elsewhere | a second into the run, an opponent within 4 m, running along the line from the ball, 8.5 m along from it, and the man on the ball is not turned his way | `0x14068E900` |
| an opponent runs with him | 14 m ahead of the ball and running on, an opponent half a metre to 2 m goalward and across runs the same way, as fast or less than 10 km/h slower | `0x14068EC50` |
| another is the nearer choice | the man on the ball has turned 90° from him and 100° from goal, has nobody in the way, and a team-mate stands within 10 m in his view | `0x14068D920` |
| a team-mate crowds him | an opponent within 7.5 m, the ball 20 m or farther, and a team-mate who can take part within 12 m | `0x14068B1A0` |
| next to the ball out wide | the ball at their byline, he beside it, outside the goal area's width | `0x14068B070` |
| the pass goes away across | nobody has the ball, he runs to one side of his team's way and the pass goes to the other | `0x140692C50` |
| the ball is level with him | both in the crossing area, within 12 m, the ball at the byline or past the penalty mark | `0x14068B920` |
| in the way to goal | the man on the ball may shoot and he stands between him and the goal | `0x140691EF0` |

One thing PES does that reads wrong and is kept as it behaves: in "straight beyond the ball" it compares the signs of two angles that are the same
angle, so the comparison always holds; it is left out here. "In the way to goal" compares bearings as plain numbers, with no care for the step from
360° to 0°. "An opponent runs with him" asks whether the ball is within 12 m after it has asked him to be 14 m ahead of it; the question stays.

## Proof

Against PES's translated functions, commit `a8da49a46` (the later commit is this text).

- `pes_match_check`, 0 differ in all ten: 711-701 seed 5 (13,217 calls), 701-702 seed 3 (12,604), 702-732 seed 7 with `--freehand 1` (10,569) at
  `--level 5`, and 701-702 seed 3 at `--level 2` (13,236). At `--level 0` no run asked them.
- Made-up situations (a harness, not kept in the tree): 52,500 calls over one match, 0 differ. PES's yes/no questions were faked there with drawn
  answers, both sides asked the same fake, and what they asked with which arguments agreed in every call. Every one of the ten answered both ways.
- Every line of the module ran in a comparison (gcov). A few one-sided conditions remain, one of them unreachable: "14 m ahead of the ball" already
  means "12 m from it".
- Whole matches in every byte of every frame, `pes_match` with these ten against the same tree with PES's own: 711-701 seed 5 (35,772 frames) and
  701-702 seed 3 (62,397), `--level 5`. Only the frame's computing time (`+0x2115c`) and the commit in `MatchDebug` differ.
- `tools/dev/translate/check_calls.py`: no call of this module or of run_stop leaves an argument out.
