# A man while his side has the ball

The second part of a man's brain (`0x1421019D0`, [ai_brain](../ai_brain/README.md)), written by hand: `0x142111DB0`. PES asks it of every man it takes
for an attacker who is not being answered for as the man at the ball. Its counterpart is [without_ball](../without_ball/README.md).

## A man of the field

He decides nothing: he does what his side has ordered (BASE_POSITION with nothing ordered). Everything below is the goalkeeper's, and only while
`0x140509890` (shared, [keeper_give](../keeper_give/README.md)) does not hand him the order as well.

## The goalkeeper without the ball

The order of a replayed match, else in a stopped shoot-out DEMO_OUT_OF_PLAY, else KEEPER_BASE_POSITION. A pass he was the last to touch and does not
hold: PLAY_LONG_PASS.

## With the ball in his hands

| when | he |
|---|---|
| the motion is the drop of the ball | is left to it |
| in play, 5 s or more since the ball's last event | punts it; with no opponent within 20 m (and a byte of his motion set) puts it down instead |
| shoot-out, stopped | DEMO_OUT_OF_PLAY |
| stopped for reason 5 and turned less than 30 degrees from a set way | throws |
| else | looks for a man |

## Looking for a man

1. He makes up his mind at one think and acts at the next (the part's `+0x10`).
2. Unless the team's flag `+0xB6EA` is set he first turns to within 15 degrees of the way his side attacks, and waits a second from the catch.
3. A man of his side who asks for it gets it: a throw within 30 m (40 m with the skill GK Long Throw), else a punt (low with GK Low Punt).
4. Else the first usable man of a list his side keeps for him (`0x1409E8840`). A throw: with the flag set only to a man free by 10 m, near the place he
   makes for (15 m), within 32 m and 45 degrees of where the keeper faces; without it "through" (KEEPER_THROWING_THROUGH), at once unless the man is
   within 32 m and the ball has been held less than 4 s. A punt (only with the flag): free by 5 m, near his place, within 45 degrees.
5. Else, in play and without the flag: with the team's flag `+0xB8A2` a punt at the best forward man (the highest ability `+0x31` among positions 7 to
   12); else GK Long Throw picks a man (`0x140509F60`), GK Low Punt picks one (`0x14050A210`), else the plain throw's pick (`0x14050A4A0`).
   With the ball out of play he waits 2 s and takes the plain pick.

The three picks are [keeper_give](../keeper_give/README.md); `docs/atlas/gk.md` describes them.

## Open

- What sets the team's `+0xB6EA` and `+0xB8A2`; which ability a man's gifts keep at `+0x31`; the byte at the motion's `+0x40`.
- The names "asks for it" (think `+4`), "the place he makes for" (think `+0x12B0`) and "in his hands" (bit 5 of the motion's flags) are inferred from use.

## Proof

- `pes_match_check`, 0 differ: 711-701 seed 5 (9738 calls), 701-702 seed 3 (6947), 702-732 seed 7 with `--freehand 1` and nonsense formations (3872).
- Every line and both ways of every condition ran in a comparison. What matches do not reach was reached by a harness, not kept in the tree: beside
  every real call three more on made-up situations (positions, orders, motion, events, flags, skills, places of the men, the keeper's list), both
  sides compared, everything put back: 29214, 20841 and 11616 calls, 0 differ. Counted with gcov.
- Whole matches in every byte of every frame, `pes_match` with this function against the binary before: 711-701 seed 5 (35772 frames) and 701-702
  seed 3 (62397 frames). Only the frame's computing time (`+0x2115c`, which differs between two runs of one binary) and the commit in `MatchDebug`
  differ.
