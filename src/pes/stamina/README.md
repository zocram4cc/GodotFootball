# A player's strength

PES's own rules for how a player tires, written by hand in place of four translated functions.

| file | holds |
|---|---|
| `stamina.hpp`, `stamina.cpp` | the rules: how large the tank is, what a tick costs, what a break gives back. No address of PES's in them |
| `pes_adapter.cpp` | where PES calls them, what they read of its match and where the results go |

- **Energy** lasts the match. Its tank depends on the stamina ability, the day's form and the length of the match. While the ball is in play each
  tick adds to it or takes from it: standing, walking and jogging win some back, running costs, sprinting costs most. Pressing and some AI
  states cost five times over. Being out of breath always costs.
- **Breath** is the short store: about seven seconds of rest fill it, about twelve of sprinting empty it, and having the ball costs extra.
- What tired legs do to a player's abilities (`0x14092AF10`) is still translated code.
- The refill of stamina after changes (`0x140523B60`) is not written by hand either.

Names marked `INF` in `stamina.hpp` say what we take a flag of PES's to mean; its effect is exact either way.

| PES's function | here |
|---|---|
| `0x140922DD0` before the match | `Fill` |
| `0x14092FAD0` every tick | `Tick` |
| `0x14092B950` breath, every tick | `Breathe` |
| `0x140923060` half-time, break of extra time | `Recover` |

Proof: `pes_match_check` runs PES's function and ours one after the other on every call of a match and compares what they leave
([developing](../../../docs/developing.md)). Evidence for the constants: [pes-re-stamina-drain](../../../docs/re/pes-re-stamina-drain.md).
