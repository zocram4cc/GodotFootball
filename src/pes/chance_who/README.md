# Who may make a chance run

`0x140606CD0`, written by hand: the [run choice](../run_choice/README.md) asks it first, and gets one bit for every man of the side who may make a
[chance run](../chance_run/README.md). Seven searches about one man are in [chance_who_search](../chance_who_search/README.md); the others it asks are still translated.

## The rules

The whole side is ruled out without the ball or with nobody to pass (`0x1405969B0`). PES also asks a switch of its own here (`0x140CA1A50`), which
always answers yes in the finished game (`mov al,1; ret`). The match's level does not rule out chance runs here but in the [manager](../runs/README.md)'s
limits. Then, for each man on the pitch:

1. What he is doing must give way to a chance run (an overlap does); after one kind of restart with the ball moved more than 4 m, one action keeps
   him; some actions keep him while he is tied to the play (`0x1405A7FE0`, `0x1405A7BE0`).
2. Searches that take him at once: a first case of its own, two named places, a third when nobody has set off, and the wide kinds while nobody is
   the starter.
3. An overlapping man goes no further. The others need: the team's word for him that he may run (`+0xB8B8`) and none that holds him back
   (`+0xC128`), not beyond a line near the goal (pitch `+0x20`), and the match's AI letting the side run at all (`0x1405938A0`).
4. With everybody back, nobody goes but side and attacking midfielders and the forwards.
5. **How far ahead of the ball he may be**, unless he is a central midfielder or plays farther forward, or is a full back without the style Defensive
   Full-back, while `0x140A4F230` says 3 or less: 21 m (15 m with the coach's tactic 1), 5 m more if he is within 12 m of the ball across the pitch
   (fading out to nothing at 30 m), at least 24 m when `0x140A50250` counts above 0, 26 m if `0x1405A5B20`; then more for **the passer**: up to 18 m as
   his number at record `+0x24` goes from 75 to 95 (10 more with the skill Weighted Pass), and the same bonus again after the limits of 37 m
   (and at least 22, 24 or 35 m in some cases).
6. Never more than 42 m from the ball across the pitch.
7. A man deeper in the queue (rank above 1) without one of the excuses must have an open way: facing within 45 degrees of him, nobody in an 80 m by 30 m
   corridor, at least 20 m away (central midfielders and farther forward), or be level enough with the other side's line.
8. At the end nothing may bar him: among other things, being far from the ball and crowded.

## Proof

- `pes_match_check`, 0 differ: 711-701 seed 5 (2221 calls), 701-702 seed 3 (2221), 702-732 seed 7 with `--freehand 1` and nonsense formations (1973).
- A check match is cut after its first 9000 frames, so every match of the same length gives the same number of calls.
- With `--level 5` (both matches) and `--level 0` (711-701): 2221 real and 333150 made-up calls each, 0 differ.
- Every line and both ways of every condition ran in a comparison (gcov). A harness, not kept in the tree, made up the answers of the searches and the
  situation (150 calls beside every real one: 333150, 333150 and 295950), 0 differ.
- Whole matches in every byte of every frame, `pes_match` against the binary of `be51d8a55`: 711-701 seed 5 (35772 frames) and 701-702 seed 3
  (62397 frames). Only the frame's computing time (`+0x2115c`) and the commit in `MatchDebug` differ.
