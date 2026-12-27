# The game on Windows

**Windows has only been tried under Wine** (Wine 11, on one PC), **never on a real Windows PC, and not in the present version.** When it was tried, matches ran
from the walk-in to the final whistle, with picture and sound, as fast as on Linux.

The programs for Windows are built on Linux. How to build and play: [the install guide](install.md#windows).

## How it differs inside

- What the two systems do differently is in `src/os`: files, memory at fixed addresses, a program run beside this one, its input and output.
- PES's memory must lie at PES's own addresses, which begin and end at pages of 4 KiB. Windows lays files into memory only by blocks of 64 KiB, so there the ranges are
  reserved and each page is filled when it is first touched (`src/os/fixed_memory_windows.cpp`).
- Sines, logarithms and the like come from Windows' own `ucrtbase`, as in PES. Linux's differ from it now and then in the last digit, so the same seed gives
  matches that can part from each other after a while. The same state and seed gave the same 5,995 frames on both, but for such last digits.
- The developer's tools `pes_match_reads` and `pes_match_check` are Linux's only.
