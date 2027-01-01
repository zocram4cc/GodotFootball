# The goalkeeper's think

What a goalkeeper of the computer's does each time he thinks (PES's function `0x142104C90`). What he answers wins over the three brains of the
players of the field, but for PASS_GET, PRESS and two of his own ([think](../think/README.md)).

| file | holds |
|---|---|
| `numbers.hpp` | **every number, with its meaning** |
| `think.hpp` | the rules, in PES's order. No address of PES's in it |
| `pes_adapter.cpp` | where PES asks, what the rules read of its match, and what is written back |

## In order

He thinks only with the ball in his own half.

1. **A shot on its way.** Looked at unless his team has sent him out and no button steers him (then he is told to press out, and looks only at a
   shot), his own buttons say leave it, or he is receiving. A penalty or shoot-out has its own part (`0x142114940`, translated).
   A shot counts when nobody has the ball, it will leave by his goal line within 249 ticks, he is in his box, and where it crosses the line is
   inside the goal with a margin of 3 m (1.5 m for the best rated) and half that above the bar.
2. **Answering it.** A keeper rated under 50, just after something happened, only tries [to save](../keeper_save/README.md). Anybody else first
   prepares the dive (`0x14210AAD0`, translated), saves, and keeps the dive going while its time lasts.
3. **Just after something happened** (an event of this frame, or his team's alarm) he saves or does nothing.
4. **A man about to shoot.** The man with the ball, or who is expected to get it, or the free kick's taker; of the other side, near enough the goal
   (15 m unless he is already shooting), facing it, with his touch between a sixth of a second and about half a second away (later for a
   better keeper). The keeper **sets himself** (PRE_SAVE_OPERATION) when the ball at that touch is 6.5 to 30 m from him (7.5 pressing, 9.5 away
   from his place), low enough to be struck, and he faces it; and the line of the shot lies within a cone: the angle the goal takes seen from where
   the ball is meant to go, over 3 to 4.7 (the more across, the narrower), between 2 and 10 degrees.
5. **In play** he then saves, [comes out or stays](../keeper_rush/README.md); pressing out without reason becomes PRESS (or PASS_GET for a pass to
   him). He is marked ready while standing or pressing, and not when the ball is more than half a second away.

## Proof

`pes_match_check`, 0 differ in four matches (711v701 seed 5 and 701v702 seed 3 at level 5, 711v701 seed 5 at levels 0 and 2, stock values;
28,364 calls, with made-up situations), every line run. Two whole matches (45,727 and 38,821 frames) with it are the translated ones in every byte of
every frame but the clock of the frame (1-1-27).

## Open

[Preparing the dive](../keeper_dive/README.md) (`0x14210AAD0`) is written by hand, unproven. What `0x142114940` (penalties), `0x140509D30` (whether the save answered), `0x140508600` (a shot in doubt) and
the team's flag that sends him out are.
What `0x142114940` (penalties), `0x14210AAD0` (preparing the dive) and
the team's flag that sends him out are. Which action he acts on at once (`0x140509D30`) and whether a shot is in doubt (`0x140508600`) are in
[keeper_shot](../keeper_shot/README.md).
