# Which motion a moving man takes

PES's choice of motion for a man who runs, steps, turns or stops. So far only its first part is written by hand; the rest is still PES's own
([what comes next](../../../docs/ports/pes-port-Movement.md)).

- **Directions** (`0x1406B9B20`, `DirectionOf`): a turn counts as one of ten directions, 45 degrees wide; straight on and right about are split into a
  left and a right one. He keeps the direction he has until the turn is 5 degrees beyond its end, so he does not waver between two motions.
- **Style of a run** (`0x1406BA2F0`, `style.hpp`): the group of motions his run is mixed from. Below 20 % energy he runs tired. When he wants to run
  clearly faster than he does, and is not near his top pace yet, he runs as one who speeds up. A dribbler with the ball at his feet (within 3 m, ahead
  of him, below half his height, not running away from him) takes the short steps of a dribble. Else he runs plainly, and while the ball is out of
  play at ease.
- **Gait of an order** (`0x1406B8DE0`, `GaitOfOrder`).

Proof: `pes_match_check` on every call of two stretches of a match and on random turns and situations, which reach every line; a
stretch of a match, frame by frame, with and without this directory.
