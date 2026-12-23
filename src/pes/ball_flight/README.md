# The ball's flight

PES 2021's ball by itself, as code to read and to change: gravity, drag, spin, bounce, friction, roll. No player, no goal frame, no net.
It stands in the place of PES's own functions in `pes_match` and gives the same bits as long as nothing here is changed.

## What runs when

PES does not step the ball from moment to moment. When somebody touches it, it works out the whole flight, 250 steps of 1/54 s (4.6 s), and
everybody reads from that track: the ball you see, the player who runs to it, the keeper, the referee.

| when | here | PES's function | called by |
|---|---|---|---|
| the ball was touched | `PredictTrack` (track.cpp) | 140876020 | the ball's update, 140872570 |
| a step later, untouched | `ContinueTrack` (track.cpp) | 140876200 | the match ball's step, 140870E90 |
| someone tries out a kick or a touch | `Step` (flight.cpp) | 140876360 | 21 functions of kicks, passes, traps and collisions |

`Step` moves the ball by `Acceleration` (flight.cpp), then, if it is below the ground, `TouchGround` (ground.cpp) puts it back and gives it the
speed and spin it leaves with. A rolling ball touches the ground anew in every step.

So a change in `flight.cpp` or `ground.cpp` holds for the flight and for everyone who reckons with it: a player judges the changed ball right.

## What to change for what

Numbers in PES's program: `flight.hpp`. Numbers in the game's file `constant_match.bin` (`ball.o`): `BallConstants` in `pes_memory.hpp`; a mod
changes them without a build, or `Tune()` in `pes_adapter.cpp` can return a changed copy.

| effect | number |
|---|---|
| shots slow down sooner | `kAirDensity_kgPerM3` up |
| the ball hangs longer in the air | `kGravity_mps2` down |
| more bend, more dip | `magnusRate` up; for very hard shots `kMagnusSpeedMax_mps` up |
| hard shots stay fast | `dragSpeedMin` down (from there up to `dragSpeedMax` the air takes less) |
| more flutter without spin | `nonSpinRate` up |
| higher bounces | `boundRate`; for the hop of a rolling ball `natualBoundA`, `natualBoundB` |
| a faster pitch | `frictionRollRateMax`, `Min`, `Stop`: the speed kept each step, so 0.982 to 0.985 is much |
| backspin bites more | `rollToSpeedMaxKPH` up |
| low shots skip less often | `gounnderprob` up |

Fields given `PerSurface` have a value for each kind of ground (the match's is `BallState::surface`).

Only the first line was tried in a match (twice the value: the first kick rises to 13.2 m, not 15.0, and is 1.9 m from its old place after 80
frames). The others are read off the formulas.

## Is it still PES's?

Two builds run PES's function beside each of these on the same state, and say where the memory or the registers they leave differ:

- `pes_ball_flight_check "$PES_EXE"`: random balls, grounds and constants, in seconds, no match needed. It reaches every line here;
- `pes_match_check`: a match, started like `pes_match`; the count comes when it ends.

After a wanted change they differ, of course: check first, change last. To go back to PES's code, delete the `PES_REPLACE` lines.

Keep the order of the operations and `float`: another order is another last bit, and 250 steps later another place. One thing is left out: at
speeds past all measure (10^19 m/s) PES's vectors get a NaN from infinity times 0 where these keep the 0.
