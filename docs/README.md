# Documentation

New here? [The project's README](../README.md) says what works and how to get to a first match.

## How PES does it

The overviews go subject by subject (passing, shooting, goalkeepers, the referee, camera, light and so on): first what PES does, in plain words, then the
detailed files.

| page | what you find there |
|---|---|
| [re/README.md](re/README.md) | how PES 2021 does things, as read in its program and its files |
| [atlas/README.md](atlas/README.md) | what every tuning value in PES's `dt18` files changes in a match; for people who tune or mod them |
| [ports/README.md](ports/README.md) | what has been built from those findings: today's match, and the history before it |
| [render/README.md](render/README.md) | how PES draws a match: light, grass, colour, weather and materials |
| [plans/README.md](plans/README.md) | old plans; all of them history |

Some pages are written to be read from start to end: [how a player decides](how-players-decide.md), with [how players defend](how-players-defend.md),
[how players run](how-players-run.md) and [how the keeper decides](how-the-keeper-decides.md), and
[where players stand without the ball](ports/readable-positioning.md). Each folder in [src/pes](../src/pes) with a README explains one part of PES's rules that
has been rewritten by hand.

## This project

| page | what you find there |
|---|---|
| [architecture.md](architecture.md) | how PES's match gets from your copy of the game to the picture |
| [developing.md](developing.md) | changing the code: where things are, replacing a PES function, finding why a match stops, tests |
| [edit.md](edit.md) | your own teams: changing a line-up, taking teams out of PES 2017 to 2021 saves, skills and goal celebrations |
| [system-file.md](system-file.md) | the game's settings in plain words: `system.conf` |
| [match-file.md](match-file.md) | match files: watching a match again, on this PC or another |
| [../tools/pes21_import/README.md](../tools/pes21_import/README.md) | taking the memory picture of PES and checking it |
| [../tools/dev/README.md](../tools/dev/README.md) | checking the translation, playing many matches unattended, other development tools |
| [../tools/dev/rendezvous/README.md](../tools/dev/rendezvous/README.md) | capturing a running PES |
| [../tools/dev/diffharness/README.md](../tools/dev/diffharness/README.md) | comparing single functions with PES's own in an emulator |
| [../tools/dev/dt18/README.md](../tools/dev/dt18/README.md) | how the atlas of tuning values is made |

The day logs in [../tasks](../tasks) record what was done, ordered and left open, day by day; the newest one is the truth about what is open.
