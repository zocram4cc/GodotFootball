# What makes a chance run worth it

Three of the searches the [chance run](../chance_run/README.md) asks are written by hand here.

## A place on the offside line (`0x14059ED10`)

The caller names a man and a place to start from. The pitch's width is cut into 33 lanes (`0x140A71990`); the lanes within a few of the man's own
are looked at, each at the depth of the opponents' offside line.

A lane is worth how open the analysis says it is (`0x140A7B2C0`, OPEN what it counts). It is worth 100 instead when one of six ways in says yes
(`0x1405A6DE0`, `0x1405A60F0`, `0x1405A73C0`, `0x1405A65A0`, `0x1405A7960`, `0x1405A7520`; of these only `0x1405A73C0` is still PES's; OPEN what each is), or when the team
has noted a place within 7 m across of it (OPEN what is noted; asked before the sixth way). The caller caps the worth.

A lane is passed over when the man would have to turn more than 45° from where he faces (unless the caller says any way), or when it is within 6 m
across of where a named team-mate is going. The worthiest lane wins; of two alike, the one nearer to where he starts.

## The one who goes for the box (`0x140603D00`)

One man at a time. In this order, he must:

- have a team state of at least 4 (OPEN) and no order 13; the ball must have somebody to pass it (`0x1405969B0`);
- be at least 5 m short of the box's front and at most 2 m outside its sides;
- have the ball no further forward than the goal area's line and no wider than the box (a ball more than 5.5 m inside the box only out wide of the goal area),
  within 17 m of him across;
- be at least 2.5 m further forward than the ball and than the passer;
- when the ball is more than 10 m to the side, face at least 110° away from it;
- be within 25 m of the ball, or 32 m when he has order 9, both he and the passer are in concept 4, and the passer has order 3;
- find no team-mate already on such a run on his side of the ball, within 8 m across and further forward; a chance run of kind 14, 16, 20 or 21
  anywhere ends the search;
- see at most 2 team-mates past the ball and at most 2 waiting in the box;
- and `0x1405988F0` must not answer below 0 (OPEN what it measures).

PES also tests for a ball past the box's front beside a man it has already refused for being that far forward; that test can never be
true and is not written.

## The run in behind for a pass (`0x14059DC20`)

He must be near the box, behind and beside the ball, with a marker level or ahead of him. Nine places past the offside line beside the marker are tried: one
he can run to onside and be passed to is worth up to 100 for nearness to goal and 100 for being there before the marker, less 100 when opponents are asked about
(bug kept: PES's lead is never below 0, so that is always taken off). The worthiest wins.

## The first case of its own (`0x14060A750`)

A man with concept 3 for whom `0x140A4C9A0` does not yet hold at 0.3: taken at once in state 47 with `0x140A580A0` at 9 to 11; else within half a second of a new action.

## Proof

UNPROVEN: not built, not compared.
