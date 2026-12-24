# Goals and assists

Who scored, whether it was an own goal, and who assisted: PES's own rules, written by hand in place of translated functions.

| file | holds |
|---|---|
| `goal.hpp`, `goal.cpp` | the rules. No address of PES's in them |
| `pes_adapter.cpp` | where PES asks, and its list of touches |

| PES's function | when |
|---|---|
| `0x14050CDA0` | the ball is in: who scored (with the own-goal test `0x14050D8C0`) |
| `0x140A3CED0` | the ball is in, and also at every shot, for the statistics: who assisted |

PES keeps the last eight touches of the ball and looks back through them. It knows a touch on purpose (pass, shot, dribble, control) from the ball
merely striking a man.

## What counts as an assist

**The last man to touch the ball before the scorer got it, if he is a team-mate.** It need not be a good pass, or a pass at all.

- **How many touches the scorer may take:** five, the shot included. A sixth, and there is no assist. The ball bouncing off his body is not counted.
- **How long he may keep it:** 4 seconds of play from his first touch to the shot. How long the pass itself was on its way does not matter.
- **An opponent touches the ball in between:** no assist, even if it only brushed him and the pass still arrived.
- **A mate is struck by it in between:** then he has the assist, not the man who passed.
- **An opponent deflects the shot into the goal:** the assist stays. What happens after the scorer's shot does not matter.
- **Rebound off the goalkeeper:** no assist, the keeper touched it last.
- **Rebound off the post or bar:** no assist either. (INF: PES's number for "struck something that is no man"; no such goal was watched.)
- **A mate's shot that reaches the scorer untouched:** counts like a pass.
- **Corner, throw-in, free kick:** the taker can assist. Nothing from before the restart counts, so a free kick or penalty shot straight in has none.
- **Own goal:** never an assist.
- **A goal that only went in off his body:** no assist, unless he played the ball himself just before.

## Who scored

The last man to touch the ball, except:

- A touch when the ball is already over the line comes too late, and so does a defender's in his own goal's last tenth of a second. The touch before counts.
- **A shot that hits a mate and goes in** is the shooter's goal, not the mate's.
- **The ball goes in off a defender.** If he played it himself (a pass, a clearance, a bad control), it is his own goal. If it only struck him, PES
  asks where the ball was going before: on its way into the goal, or up to 2 m beside the post, it is the opponent's goal. Going wider than
  that, or away from the goal, it is an own goal. The goal then goes to the last opponent to touch it, or, if that one was only struck, to the mate who shot.

## Proof

`pes_match_check` ([developing](../../../docs/developing.md)) with a development harness (not in the repository) that puts random lists of touches into
a running match's memory: 0 of 80,600 differ for either function, among them 11,657 assists, 8,492 goals taken from the defender and given to an
opponent, and 4,632 given to an earlier touch of the same side. Every line here ran. Four stretches of play, 9,000 frames with two goals, are the same
with PES's judge and with ours, byte for byte. Not the same: a man who left the pitch since he touched the ball. PES always gives him an own goal;
here he is judged like the others. In play a restart lies between.

Evidence: [pes-re-duels-fouls](../../../docs/re/pes-re-duels-fouls.md), section 2.9.
