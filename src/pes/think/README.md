# A man's think

## The whole of it

Each time PES asks a man to think (`think.hpp`, PES's function `0x140929A00`):

1. While the match's counter is 22 (what it counts is not known): is it his turn to think this frame ([think_cadence](../think_cadence/README.md))?
   If so he acts (below); if not, the order he has is kept ([think_cadence](../think_cadence/README.md)).
2. A man who has hesitated for more than 0.2 s with the ball in his own half is marked to move differently.
3. **A goalkeeper** on guard is told how to move for a ball that comes at him: after a touch he made, as a ball goes out past his post, and by a
   human's button against a penalty.

## Action and command

Once he acts (`act.hpp`, PES's function `0x14092A340`):

1. **Scripted cases** come first, without any thinking: a training drill holds him; he takes no part (a goalkeeper may throw); a drill decides;
   a shoot-out waits for the next goalkeeper; a dead ball (run free by a human's pad, an order of the scene, or the pause of a stopped ball).
2. A man already told what to do is left alone.
3. He chooses an action (below).
4. **His reaction delay:** while it runs, what he chose becomes a wait, unless the ball was struck away from his side and nothing tells him to
   look up at once, or it is something that cannot wait (a run on a pass-and-go, a human's long ball or tackle...).
5. **Last changes:** standing turned away with the ball becomes a feint; a tackle PES forbids becomes nothing; "match up" and "press" may become
   a delay.
6. The action becomes the command, and the man's order of this think is kept for the next one. A man the ball has just reached in his feet, with a
   pad on his side, has his pace for the next touch set as well.

## Which action a man takes

Each time a man thinks he first gets an **action**: what he is doing now (run free, press, dribble on, a goalkeeper's save...). `choose.hpp` is
PES's rules for it (function `0x14092C9F0`); `choose_adapter.hpp` shows the match to them.

1. **A goalkeeper** first asks his goalkeeper's brain. While he has a reaction delay it may say nothing but what cannot wait.
2. **Where the action comes from**, one of:
   - a human's button: a pass or shot button gives its action;
   - a dead ball a human takes and has pressed nothing for: he waits (a thrower stands ready);
   - else **his own brain** (with the ball, without it, or the other side having it: [ai_brain](../ai_brain/README.md)).
3. The goalkeeper's answer wins over that, unless it only says to receive a pass, to press or to stand in his place.
4. A run his side ordered (a run into space, a one-two) takes over while he is still in his own kick, once the kick is 60% of the way to the ball.
5. **What he is already doing is kept while its motion runs**: a goalkeeper's save, jump, throw or punt is not dropped for a new idea until the
   ball has come or gone.
6. Last corrections: for the restart, for the goalkeeper, the man who goes after a penalty, and the celebration pause of a stopped match.

## Proof

The whole think (`0x140929A00`): `pes_match_check`, 0 differ in four matches, at levels 5 (420,388 and 363,969 calls), 0 (342,812) and 2
(294,648), every line run with made-up situations. Two whole matches (35,772
and 62,397 frames, level 5) with it are the translated ones but for the clock of the frame and the build's commit (31-12-26).

The command (`0x14092A340`): `pes_match_check`, 0 differ in four matches, at levels 5 (711v701 seed 5: 190,016 calls; 701v702 seed 3: 170,736),
0 (173,819) and 2 (154,410), every line run with made-up situations. Two whole matches (35,772 and 62,397 frames, level 5) with it are the
translated ones in every byte of every frame but the clock of the frame and the build's commit (31-12-26).

The choice (`0x14092C9F0`): `pes_match_check`, 0 differ in two matches (711v701 seed 5: 161,198 calls, 701v702 seed 3: 129,801), every line run. A match of the computer
against itself has no button, no human at a dead ball and few of the goalkeeper's states, so those were made up in the match's memory (some 2,700
situations); they found two faults no whole match would have shown: the button handed as an argument was read from the turn, and the rule for
which pad may take a dead ball was wrong. Two whole matches (35,772 and 62,397 frames) with it are the translated ones in every byte of every
frame but the clock of the frame and the build's commit (31-12-26).

## Open

- `may_change.hpp` (`0x140509E50`, by hand: seven actions each belong to one motion of the body): **UNPROVEN: not built, not compared.**
- `0x1409F5360` and `0x1409F5260` (the corrections for the restart and the goalkeeper) are [restart_action](../restart_action/README.md) and [action_correction](../action_correction/README.md).
- In the dead-ball case PES also asks whether the ball is stopped and in play for him, and would then only keep the last order; after the tests
  before it that cannot happen, so the rules leave it out.
- What makes the command of an action (`0x1409F5240`) is [side_orders](../side_orders/README.md).
- PES asks "does someone hold the ball" in step 6 by testing for anybody but man 0; surely meant anybody. It is kept as PES does it.
