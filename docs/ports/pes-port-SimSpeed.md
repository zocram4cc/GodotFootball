# SimSpeed: what a translated function costs, and the form that costs less

State: the preparation without the PC. **No time was measured**: every number below is a count of instructions, taken from the
processor's own counter or from the compiled objects. Whether fewer instructions are less time, and by how much, is for the
measurement run on a quiet PC.

## 1. What a translated function costs (read from the code)

A translated function works on a `PesState` in memory (`src/pes/translated/pes_state.hpp`): 16 registers, 16 vector registers and
five flags.

| PES | the layer, as built (`clang++ -O1`) |
|---|---|
| a register | a load or a store in `PesState`; the compiler cannot keep it in a processor register over any call, and a memory access is a call |
| the flags | each compare or arithmetic instruction that something later reads writes its flags as bytes; a float compare tests for NaN and writes five |
| a read or write of 1 to 8 bytes | a call of `Read<N>` / `Write<N>` (never inlined): 25 / 21 instructions on the fast path. In `pes_match` the "region" is all of memory (`flat = 1`), so `Near` looks up one of 16 remembered spans and answers the address it was given |
| 16 bytes | `rd128` / `wr128`, a call of about 35 instructions; the value comes back in two general registers and is put together again |
| a vector instruction | load from `PesState`, the instruction itself, store to `PesState` |
| `CALL` | the return address written through `Write<8>`, then a call that takes the state |
| a call through a table | also `pes_dispatch_lookup`: a binary search over 75,841 addresses, **194 instructions** (counted over 65,536 random targets). In `pes_match` the call first passes the program's own list (`apps/pes_match_dispatch.cpp`: a `std::map` of 147 guarded functions, four comparisons), not counted |

## Five functions

Instructions executed for one call, callees included, the same inputs for every column. All forms give PES's own result on 20,000
random inputs each (return value, the matrix written, the stack pointer, a kept register).

| function | what it is | PES | layer -O1 (today) | -O2 | -O3 | -O1 -march=native | -O3 -march=native | `--locals` | `--locals --identity-memory` | same, -O3 -march=native | by hand, -O1 | by hand, -O3 -march=native |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 0x14043A0A0 | two angles wrapped, float, no memory | 24 | 104 | 56 | 56 | 104 | 56 | 56 | 56 | 43 | 35 | 31 |
| 0x14002A490 | 4x4 matrix product, packed | 49 | 1712 | 1690 | 1690 | 1676 | 1653 | 1679 | 71 | 71 | 71 | 55 |
| 0x1403842A0 | search in a map by name, string loops | 430 | 4455 | 4020 | 4020 | 4329 | 3894 | 4523 | 630 | 613 | 727 | 480 |
| 0x1403FB410 | a block asked of a heap through its table | 41 | 681 | 653 | 641 | 665 | 625 | 774 | 267 | 255 | 247 | 247 |
| 0x140458740 | an angle from a vector: five callees, keeps xmm6 | 163 | 1599 | 1486 | 1486 | 1561 | 1448 | 1860 | 461 | 434 | 442 | 442 |

Instructions in each function's own compiled object (PES's: in the function), callees not included:

| function | PES | -O1 | -O2/-O3 | `--locals` | `--locals --identity-memory` | by hand |
|---|---|---|---|---|---|---|
| 0x14043A0A0 | 35 | 164 | 78 | 75 | 75 | 46 |
| 0x14002A490 | 49 | 441 | 435 | 454 | 72 | 72 |
| 0x1403842A0 | 64 | 180 | 171 | 343 | 118 | 113 |
| 0x1403FB410 | 62 | 248 | 251 | 533 | 290 | 139 |
| 0x140458740 | 26 | 244 | 170 | 424 | 188 | 65 |

Read from the table:
- The memory access is the cost. A compiler flag alone changes little where memory is touched; it halves the float leaf.
- Local registers without plain memory bring nothing (column `--locals`): the registers have to be saved around every access call.
- Both together come near the hand-written form. The hand form also writes back only what the Windows x64 rule lets a caller see,
  which section 3 shows is not allowed in general.
- 0x1403FB410 stays at six times PES: about 194 of its 255 instructions are the one lookup of the call through a table.

## The switch

`tools/dev/translate/build_layer.py`, all off by default. With `--locals` off the generated text of the five functions is the same
to the byte as before and as in an already built layer.

- `--locals`: a function's registers and flags are its own locals (`src/pes/translated/pes_regs.hpp`). The statements are
  unchanged. What the function changed is written back before every call and at the return, all of it is read again after the call.
  Unknown callers and callees need nothing else: the form leaves what the plain form leaves, whatever PES does with its registers.
- `--identity-memory` (only with `--locals`): a read or write is a plain load or store at PES's address.
- `--cxxflags "-O3 -march=native"`: more compiler flags.

Checked: `tools/dev/translate/test_local_registers.py` (in ctest as `translate_local_registers_test`) translates functions that
break the calling rule, compiles all three forms and compares registers, flags and memory; it fails when the write before a call,
the read after it or the write at the return is taken out. All 75,841 listed functions translate in the form; a sample of 379 that
holds every kind of call and helper compiles. **Not done:** the whole layer was not compiled in the new form, and no match ran in it.

## 3. What stands in the way of a shorter form

Counted over the 75,841 listed functions by a static scan of PES's code (`.impdata`, the packer's 15,750, apart). It follows every
path, also ones that cannot happen, so the register counts are upper bounds.

| case | PES's plain code (60,091) | packed code (15,750) | what it means |
|---|---|---|---|
| reads rcx, rdx, r8 to r11, xmm1 to 5 or flags after a call without having set them | 1,748 | 1,234 | the callee was known to leave them alone (PES's whole-program optimization): **no register is dead at a call** |
| hands a register on to a later call over an earlier one | 1,354 | 379 | the same, seen from the callee |
| reads rax, r10, r11, xmm4, xmm5 or flags on entry | 3,078 | 8,846 | a result-only write-back would lose its input |
| reads a kept register (rbx, rbp, rsi, rdi, r12 to r15, xmm6 to 15) on entry | 2,374 | 9,167 | pieces of a function listed by themselves |
| leaves a kept register changed | 121 | 10,674 | the same |
| listed address inside another function | 2,716 | 363 | translated as a function of its own |
| jumps into the middle of a function / calls into one | 29 / 527 | 5 / 1 | the same |
| goes on through a register or memory | 723 | 46 | a lookup, as a call |
| calls through a register or memory | 9,102 | 227 | a lookup each |
| has an exception or cleanup handler in `.pdata` | 17,158 | 30 | nothing in the layer unwinds; an import that throws is not modelled (INF) |

One case read instruction by instruction: the arctangent 0x140A92D40 keeps 0 in xmm4 and the input in xmm5 over its call of
0x140A92DC0, which uses xmm0 to xmm3 only.

So the form may not use the calling rule to drop a write or a read, and it does not: it writes everything changed and reads
everything again. That also covers the rest:

- **Hooks and `--wrap`** (25 symbols), the 291 functions `pes_match` defines itself and the emulator of `pes_match_emulate` all take
  the state at a call, where it is complete.
- **`pes_match_check`** and the diff harness record writes and reads in `PesMem`. `--locals` keeps that; `--identity-memory` does
  not, so a library for the check is built without it.
- **Address 0** reads as 0 in `PesMem` and faults as a plain load. Whether a match reaches it is not known; the run's frame
  comparison would end there.
- **One thread.** Plain loads may be merged or moved by the compiler. That is right while one thread runs the frame, as now.
- **`-march=native`** allows fused multiply-add in C++ expressions. The translated float instructions are single SSE instructions
  and are not affected; the frames have to be compared all the same.

A shorter form than this one would need each function's true inputs and outputs, found across the whole program. The counts above
are what that analysis would have to get right.

## Worth doing next (inferred from the counts)

1. `--identity-memory` with `--locals`, if the run shows equal frames and less time.
2. A direct table from address to function in place of the binary search, and in front of it no `std::map`.
3. Only then -O2/-O3 and LTO: they act on what is left.

## The measurement run (not run)

A script in the lane's scratch folder, for a quiet PC: builds the layer as it is, -O2, -O3, -O3 with `-march=native`, the new form
and the new form with -O3; then for each the stretch of 3,000 frames five times, `perf stat` and `perf record` by function and by
PES's module (modules inferred from the run-time type names), and whole matches (701 against 702, seed 3) five times with every
frame compared. It also runs PES's own machine code on the stretch's state (`native_replay.cpp`, modes `model` and `cpp`) as the
first bound; whether that runner carries a state saved by `pes_match_emulate` is not tried.

It runs `pes_match_emulate` from a start state of PES's own, because `pes_match` cannot go on from such a state.

6.6 ms against 13 ms is **not explained**. One thing is in an old run's log: its first 6,000 frames took 30 s (5 ms a frame), the
next 6,000 took 76 s (13 ms), so the part of the match a median covers matters. The script splits play from the rest, runs three
matches at once and repeats the match of the 6.6.
