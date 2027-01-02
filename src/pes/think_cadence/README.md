# How often a man thinks

PES does not let all 22 make up their minds in every frame. Each frame (54 a second) it asks of every man whether he thinks now or goes on with what he was
told last. PES's own rules, written by hand in place of two translated functions.

| file | holds |
|---|---|
| `numbers.hpp` | **every number, with its meaning.** The one place to change how often they think |
| `cadence.hpp` | the rules: every how many frames a man thinks. No address of PES's in it |
| `keep.hpp` | the rules of a frame without a think |
| `pes_adapter.cpp` | where PES asks (0x140928710, 0x14092A010), and what the rules read of its match |

"Every third frame" is counted from the frame and the man's number, so the men of one rhythm take turns.

## Who thinks in every frame

- a man a human steers, unless he delays or presses and still has a reaction delay;
- everybody while the ball is stopped, the takers at a restart, and each man on his first think;
- the men of the field in the first frame of play, and while they have a reaction delay;
- a man whose brain for the man at the ball is on.

## A man of the field

The first that fits:

| he | every |
|---|---|
| has a new order he is not yet following, or no order and is not going to his place | 1 |
| waits for a pass, breaks the line, delays, presses | 2nd |
| makes a run within 5 m of the opponents' line of defence or beyond it, or marks | 3rd |
| is ordered to delay, press, mark or face the carrier; or is his side's man for the ball | 1 |
| anything else | 3rd |

## When the ball is not his business

A man of the field who neither has the ball nor is his side's man for it thinks **only during a run** (or going to meet a cross), in two cases: before his
side has had a think of its own, and in the two frames after a mate has played the ball to somebody else.

## The goalkeeper

| the situation | every |
|---|---|
| the frame after the ball was played, unless he is in a save or was just told to clear | not at all |
| he throws or punts | 1 |
| in a save or a jump: another has just touched the ball, a shot, the ball within 6.5 m, flying at him, or he runs at it | 1 |
| in a save or a jump, otherwise | 9th |
| the ball not in his third | ticks a second / 5 (every 10th) |
| in his third: a shot, or the ball within 5 m, or less than 3 s from him | 1 |
| in his third, else | 2nd |

## A frame without a think

His last order stands (`keep.hpp`), except: a pass, a cross or a shot is never carried on; a keeper's kick, throw or save only while his motion is still
that. A man PES holds back (a defender slow to react, `0x140A54220`, not yet read) goes at most at pace 2 after 0.1 s and pace 1 after 0.3 s.

## Asked of other modules

The test that holds a man back (`0x140A54220`, [support_place](../support_place/README.md)) and the brain for the man at the ball switching on (`0x14210E200`,
[brain_gate](../brain_gate/README.md)). What some flags mean is open (marked in `cadence.hpp` and `pes_adapter.cpp`).

## Proof

`pes_match_check` ([developing](../../../docs/developing.md)) in two matches (30,000 frames each), with a development harness (not in the repository)
that every third call also puts a made-up situation into the match's memory: 0 of 1,030,622 questions whether a man thinks and 0 of 554,526 frames
without a think differ, and every line here ran. Not yet done: a whole match with these functions against PES's, byte for byte.
