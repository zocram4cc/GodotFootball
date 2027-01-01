# Who may make a chance run: the searches

Seven questions about one man, asked by [who may](../chance_who/README.md) and by the [chance run](../chance_run/README.md), written by hand.
"Ahead" is toward the goal his side attacks.

## Taken whatever the ordinary tests say

- **The wide man outside** (`0x1406087A0`): a Prolific Winger within 5 m of the touchline, with no order to aim crosses at him. He goes at once if he
  stands on the other flank than his place in the formation. Else the man on the ball must be a Goal Poacher, the ball must be out wide (the nearer the
  goal line, the farther from the touchline it may be), and level with or ahead of the ball he goes only with the ball within 20 m of their goal line.
- **The one the last touch was for** (`0x140608AC0`), for half a second, 5 to 20 m from the ball, central midfielders and farther forward, and a
  full back only as Full-back Finisher. Below a second striker not a Creative Playmaker or Orchestrator. The wider of the three ways asks: last third,
  not more than 1.5 m ahead of the ball, outside the ball toward the touchline, near their goal line.
- **Behind the man on the ball** (`0x140609350`): the man on the ball is within 7.5 m of the middle, turned and moving toward this man's side; this man
  is 1 to 7.5 m behind him and at most 9 m across, the ball is low, and no other team mate is near the spot.

## The last look

- **A Target Man** (`0x1406046B0`) goes only near the ball, high up and ahead of it, with the ball behind him as the side attacks, and with an
  opponent placed so that `0x14069CD40` answers 0 or more. Other styles pass this test.
- **The man `0x140A63020` names** (`0x140609E60`): while he is set to play, a man 10 m or farther from the ball is barred unless his way 10 m ahead
  lies within 45 degrees of that man's facing and 22 m or more from the ball.

## Turned into a chance run

- **A Goal Poacher while nobody has the ball** (`0x140604490`), after a pass or touch that sends it at least 12 m along the pitch, his way within 45
  degrees.
- **A man who has been pulling away for 0.3 s** (`0x140606860`) near their goal line, outside the ball, the man on the ball within 18 m and facing him:
  he runs to where his line to goal meets the line `0x140599E90` gives.

OPEN: the team's concepts 3 and 8 (`0x140A41B30`), the event's types 1 and 3, the record's flag (bit 27) and action `0x48`, the pitch's `+0x14`.

## Proof

Seven more (`bars_adapter.cpp`): `0x140609B40`, `0x14060A100`, `0x140608570`, `0x1405AAF00`, `0x1405A5400`, `0x1405A0D20`, `0x1405A5B20`.

UNPROVEN: not built, not compared.
