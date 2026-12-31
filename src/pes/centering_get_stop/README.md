# When the centering-get run stops (`0x14061A640`)

PES's run to get on the end of a cross (action `0x26`). This is only its stop test; who makes the run is still translated. Written by hand.

He stops when play has stopped, the ball is lost, or nobody is left who has or is after it. He keeps going while he is being passed to (a pass of kind 8
or 9 from the carrier or the man at the ball) or the way to him is free (`0x1405A7FE0`, `0x1405A7BE0`). Then, in this order:

- **nothing more to wait for** (`0x14061B110`): he is near the goal line, has run a second, turned away from goal and moved, with the ball at least
  6 m behind him, and nothing keeps him in (instruction 7 of the coach, a concept of his);
- **left at the back** (`0x14061AD10`): within 32 m of the ball but not where he should be: not out wide past it, not level with it and making for
  space, or waiting by the far post if his note says so;
- it lasts a second at least; then `0x140645BA0`, a crowded corridor after 3 s, a lane test for some positions, being down or hurt, stop it;
- else, unless the carrier's body is busy (`0x140A6E340`), by where he is: past the goal line while slow or turned away; very close to a ball that is
  wide; too many of ours running in (`0x140642D00`) when his note is a 5; and a midfielder or defender stays on only while the ball is well short of the
  box.

## Proof
