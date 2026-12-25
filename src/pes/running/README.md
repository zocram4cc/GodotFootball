# How fast a man runs

PES's own rules for the speed of a run, written by hand in place of thirteen translated functions.

| file | holds |
|---|---|
| `numbers.hpp` | every number, with its unit. The one place to change them |
| `pace.hpp`, `pace.cpp` | how fast he can run, what holds him back, how quickly he changes his speed |
| `curve.hpp`, `curve.cpp` | how sharply he bends his run and how far he leans into it |
| `pes_adapter.cpp` | where PES calls them, what they read of its match and where the results go |

PES has no speed in metres a second for a man. It has a **pace** from 0 (a slow walk) to 1 (the fastest sprint of its motions); his motion is mixed for
that pace, and the motion carries him.

- **Top pace** comes from the Speed ability, by its square, so the last points count most. Below 20 % breath he loses up to 20 points of it. A tall man
  has a lower top pace that makes up for his longer step.
- **Getting there** takes 1.25 to 1.4 s for a whole unit of pace, by Acceleration; the last part, from 0.6 to his top, takes 1.75 to 1.9 s however high
  the top is. Braking is a little quicker. At 10 % breath and below Acceleration drops as well.
- **Turning** takes away what he runs faster than pace 0.5, all of it at a right angle. The faster he is, the wider his curve.
- **Without a task at the ball** he runs at 93 % of his top pace at most, down to 88 % when tired or when he defends badly. The man with the ball, the one
  it is played to, the one who goes to the carrier and the one a pad steers have all of it, 96 % when tired. Nobody is held back while an attack of
  either side runs. Neither is Usain Bolt, whom PES
  knows by his number, nor who has our skill "All Out" ([player_skills](../player_skills/README.md)).
- **Shoulder to shoulder** a man with more Physical Contact slows him by up to a fifth.

What is taken from the match but not understood keeps its address in its name (`kTeamUnknown_B8C4`). Names marked `INF` are our reading.

| PES's function | here |
|---|---|
| `0x1406CBF70` one tick of a run | `RunsOn` |
| `0x1406CBC10` leaning | `Leans` |
| `0x1406F99F0` his top pace, once a tick | `HighestPace` |
| `0x1406E66D0`, `0x1406EAB00` | `PaceAfterATick`, `SecondsToChange` |
| `0x1406E9F90` | `Nimbleness` |
| `0x1406B9E80`, `0x1406B9AA0` | `PaceOfSpeed`, `SpeedOfPace_mPerS` |
| `0x1406B9E50`, `0x1406BA030` | `PaceOfGait`, `GaitOfPace` |
| `0x1406BA180` | `BendsBy` |
| `0x1406BA070`, `0x1406E9F10` | `PlayingAStep`, `PlayingATurn` |

Proof: `pes_match_check` runs PES's function and ours one after the other on every call of a match and compares what they leave
([developing](../../../docs/developing.md)); the same on random inputs that reach every line; and a stretch of a match, frame by frame, with and without
this directory. Evidence for the constants: [pes-re-anim-select](../../../docs/re/pes-re-anim-select.md) 3 and 4.
