# How the keeper decides

What PES 2021 does for a goalkeeper of the computer's. Part of [how a computer player decides](how-players-decide.md). Numbers in metres, seconds and
degrees. **INF** inferred, **OPEN** not understood. *Unchecked*: written by hand from PES's program, not yet run beside PES's own function.

He has a brain of his own. What it says wins over the three brains of the players of the field, except where it only says to receive a pass, to press or
to stand in his place.

## When he thinks

With the ball near or flying at him every frame; in his third every second frame; with the ball elsewhere every tenth frame, about five times a second
([think_cadence](../src/pes/think_cadence/README.md)). While he still has a reaction delay his brain says nothing but what cannot wait. A shot acts on
some orders without waiting ([keeper_shot](../src/pes/keeper_shot/README.md) *unchecked*).

## The order of his think

[keeper_think](../src/pes/keeper_think/README.md), only with the ball in his own half:

1. **A shot on its way:** nobody has the ball, it will cross his goal line within 249 ticks, he is in his box, and it crosses inside the goal with a
   margin of 3 m (1.5 m for the best rated).
2. **Answering it:** a keeper rated under 50, just after something happened, only tries to save. Anybody else prepares the dive, saves, and keeps the dive
   going.
3. Just after something happened he saves or does nothing.
4. **A man about to shoot** (within 15 m unless already shooting, facing goal, his touch a sixth of a second to about half a second away): he **sets
   himself** when the ball is 6.5 to 30 m from him and the line of the shot lies in a narrow cone (2 to 10 degrees).
5. **In play** he then saves, comes out or stays.

## Coming out

[keeper_rush](../src/pes/keeper_rush/README.md). **No luck and no points.** Asked every frame, so he can turn back.

**An opponent has the ball.** He looks 1.1 s ahead; the ball has to be nearly in front of goal (6.4 m to each side, 17 m for an Offensive Goalkeeper).
He goes if he is there first (within 0.3 s, and over 1 s before the man) or if his way is less than half the man's way to goal. If not surely first, he
has to face the ball: within 10 degrees with GK Awareness 99, 14 with 60. He does not run into a pass he can read: with Awareness 99 he reads the
kicker's last 0.25 s, with 40 nothing. At a shot he goes only from within 6 m of the ball.

**Nobody has it.**

- Not if he needs over 3.3 s.
- A low ball: the opponent must need 1.2 times as long as he does (1.3 for a Defensive Goalkeeper, 1.1 for an Offensive one).
- In the goal area he goes even if late, when the opponent needs over 1.2 s.
- To the side he covers 14.6 m from the middle (Defensive 9.2, Offensive 20.1).
- A high ball in the box he takes if his hands are on it first.
- A mate who can have it 0.5 s before the opponent and at most 1.2 s after him gets it.
- A ball going past the goal he leaves, unless everybody else needs 4 s more than he does.

M. Neuer, by his number, or anyone with the Sweeper Keeper skill, comes out for balls every other keeper leaves.

## Saving

[keeper_save](../src/pes/keeper_save/README.md). **He does the first thing in the list that he can do.** Whether he can is asked of PES's motions.

**Nobody has the ball** (shot, cross, rebound): its speed where he meets it and his ability to catch decide.

| ability to catch | catches below | punches below | faster |
|---|---|---|---|
| 40 | 64 km/h (72 from over 20 m) | 92 | pushes it away |
| 80 | 68 km/h (84) | 104 | |
| 99 | 70 km/h (90) | 110 | |

- A ball straight at him: 10 percent more if he faces it, 20 if struck from over 30 m.
- For 0.25 to 0.5 s after an opponent's kick (shorter the better he catches) he only pushes it away.
- Running one way with the ball on the other, he only pushes it.
- What does not reach: snap under it, punch, push away or scoop.
- An opponent who can get at it: punch, or clear near the edge of the box.

**An opponent has the ball:** tackle, catch, scoop a ball below 0.5 m, punch a higher one; clear a free one, block. Outside his box: clear or block. When
nothing reaches: tackle, block, late block, see it off.

The "can he" questions and the helpers around a save are mostly *unchecked*:

| question | module |
|---|---|
| does he catch, punch or neither | [keeper_hands](../src/pes/keeper_hands/README.md) |
| preparing and planning a dive | [keeper_dive](../src/pes/keeper_dive/README.md) |
| may he block an opponent's strike | [save_long](../src/pes/save_long/README.md), [keeper_block_point](../src/pes/keeper_block_point/README.md) |
| may he clear it | [save_reach](../src/pes/save_reach/README.md), [keeper_clear_way](../src/pes/keeper_clear_way/README.md) |
| is somebody in the way, where to play it, does a quick ball stay | [save_plan](../src/pes/save_plan/README.md) |
| which frame of the ball's way he goes for | [keeper_ball_frame](../src/pes/keeper_ball_frame/README.md), [keeper_claim](../src/pes/keeper_claim/README.md), [box_claim](../src/pes/box_claim/README.md) |
| against a man on the ball in his box | [keeper_takes_it](../src/pes/keeper_takes_it/README.md) |
| a high ball that drops, his own man bringing it | [keeper_asks](../src/pes/keeper_asks/README.md) |
| what he keeps between frames | [keeper_memory](../src/pes/keeper_memory/README.md) |

## A penalty

[keeper_penalty](../src/pes/keeper_penalty/README.md) *unchecked*. **A computer keeper does not read the kicker.** At one moment of the kicker's run he
draws one of three: one side, the other, or stay. Two frames after the kick he goes the way drawn. Only if he drew "stay" does he look at the ball: a
save on his feet, else a dive, else he lets it go. A ball more than 1.2 m wide of him is answered only after 0.2 s.

The same module decides letting a ball go: it goes out over the goal line, he watches it, nobody gets there within a third of a second, and it passes
clear of the post and of him.

## With the ball

In his hands ([side_has_ball](../src/pes/side_has_ball/README.md)): in play, 5 s after the last event he punts (or puts it down with no opponent within
20 m). Else he turns up the pitch, waits a second, and gives it to a man who asks (a throw within 30 m, 40 m with GK Long Throw; else a punt), or to the
first usable man of his side's list. GK Long Throw and GK Low Punt choose their own kind. May he throw at all:
[keeper_may_throw](../src/pes/keeper_may_throw/README.md) *unchecked*; the three picks of a man: [keeper_give](../src/pes/keeper_give/README.md)
*unchecked* (the man worth least against the other side).

At his feet, four thoughts of his own:

| thought | rule | module |
|---|---|---|
| get rid of it | pressed (an opponent within 12 m of the ball, 15 far from goal): clear | [carrier_keeper_clear](../src/pes/carrier_keeper_clear/README.md) |
| short pass | little room, or after a second on the ball | [carrier_keeper_short](../src/pes/carrier_keeper_short/README.md) |
| long pass | urgent with an opponent within 15 m or after 3 s; else after more than a second | [carrier_keeper_pass](../src/pes/carrier_keeper_pass/README.md) |
| carry it out | deep in his box, 15 m of room, nobody near the spot | [carrier_keeper_carry](../src/pes/carrier_keeper_carry/README.md) |

Whom he picks ([keeper_mate](../src/pes/keeper_mate/README.md) *unchecked*): short, the first mate in the team's list who is 5 to 40 m away, open and
facing him (a Classic No. 10, INF, at once); long, 35 m or more within 80 degrees of the attack, a later man replacing the first by being 5 m farther
up or, about level, taller. No ball from one wing to the other.

How alert he (and anybody) is to the ball: [alertness](../src/pes/alertness/README.md), [reaction](../src/pes/reaction/README.md) *unchecked*.

## Open

- Where exactly he stands when nothing happens.
- What preparing a dive, a shot in doubt and the team's flag that sends him out do.
- What the goalkeeper's own carry thought makes him do in the field players' list.
