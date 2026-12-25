# Which motion a moving man takes

PES's choice of motion for a man who runs, steps, turns or stops. So far only its first part is written by hand; the rest is still PES's own
([what comes next](../../../docs/ports/pes-port-Movement.md)).

- **Directions** (`0x1406B9B20`, `DirectionOf`): a turn counts as one of ten directions, 45 degrees wide; straight on and right about are split into a
  left and a right one. He keeps the direction he has until the turn is 5 degrees beyond its end, so he does not waver between two motions.
- **Gait of an order** (`0x1406B8DE0`, `GaitOfOrder`).

Proof: `pes_match_check` on every call of two stretches of a match and on random turns, which reach every line.
