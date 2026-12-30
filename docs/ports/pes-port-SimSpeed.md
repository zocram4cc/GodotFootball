# SimSpeed: what a translated function costs, and the form that costs less

Where sections 0 to 8 write `--locals --identity-memory`, or "the new form", they mean what `tools/build_pes_layer.sh` now builds
by default. Those two flags no longer exist. "Today's" or "the old" form is what `--by-lookup` builds now. Since then the default
also writes back less around direct calls (section 10). Of the measurements in sections 0 to 8, only the second timing in section 0 has that in it.

State: **measured** (section 0). Sections 1 to 6 are counts of instructions and cache lines from the preparation; 7 is byte
equality, 8 the pure start.

## 0. Measured (29-12-26)

Ryzen 7 5800X3D, one core, clock not fixed (governor `performance`, boost on). Desktop programs (system monitor, browser, chat)
were running; no build, match or film. Match 701 against 702, seed 3, teams and settings as the menu gives them.

| build | ms a frame of play (median) | times real time (frame of 1/60 s) | the whole match, 65,999 frames | 3,000 frames of play, median / mean / worst 1% |
|---|---|---|---|---|
| before (base) | 16.1 | 1.0 | 13.3 min | 16.16 / 16.47 / 27.7 |
| + one lookup at calls through a table | | | not timed | 13.10 / 13.35 / 24.2 |
| + `--locals --identity-memory`, **-O2** | **4.8** | **3.5** | not timed | 4.81 / 4.91 / 9.0 |
| the same, -O3 -march=native | 7.2 | 2.3 | 5.6 min | 7.37 / 7.69 / 18.5 |

- Matches at once on 8 cores: **not measured**.
- Whole matches: one run each. Stretch: three runs each, medians within 0.2 ms of each other.
- All builds are `pes_match_emulate`. Its base walks the start's stand-ins at every call through a table (14.5% of its samples);
  `pes_match` never did. So base in `pes_match` would be nearer 13.5 ms (inferred), and the lookup's gain there smaller.
- **-O3 -march=native is slower than -O2** with about the same instructions and cache misses. It has about half as many again of one
  stall: a load that has to wait because it cannot take its bytes straight from a store just before it ("store forwarding" failed,
  counter `ls_bad_status2.stli_other`, 3,000 frames: 2.45 thousand million against 1.63). The samples of that counter point only
  roughly at instructions; what recurs is a 16-byte load of a saved vector register behind narrower stores. Only 5% sit behind a
  32-byte load, so 32-byte copies are not the main part. Whether the stall explains all of the difference is not shown.

### PES's own machine code (the first bound)

A capture of the running game (not the match above). PES's code and both forms of the layer run the same 3,000 frames on the same
memory (`native_replay.cpp`, one core, five runs each in turn, the median of the five).

| ms a frame | median | mean | worst 1% | spread of the run medians | times PES (median) |
|---|---|---|---|---|---|
| PES's own code | 1.29 | 1.64 | 2.99 | 1.28 to 1.53 | 1 |
| the default form | 3.10 | 4.01 | 7.57 | 3.09 to 3.13 | 2.4 |
| the old form | 9.12 | 11.31 | 19.86 | 9.08 to 9.34 | 7.1 |

| counters, whole process (thousand million) | cycles | instructions | per cycle | branch misses | L1 data misses | L2 misses | data TLB misses |
|---|---|---|---|---|---|---|---|
| PES's own code | 23.6 | 39.3 | 1.66 | 0.155 | 0.662 | 0.815 | 0.017 |
| the default form | 55.1 | 106.5 | 1.93 | 0.217 | 0.759 | 2.138 | 0.021 |
| the old form | 150.3 | 375.7 | 2.50 | 0.294 | 0.741 | 2.462 | 0.019 |

Both sides use the runner's own stand-ins for Windows, and the layer borrows three functions from PES (0x141217400, 0x14147F6D0,
0x14149B870). Afterwards both forms' memory differs from PES's in the same 28 words. PES's code does not run on a start of PES's own,
so this capture is the bound.

Timed again on a quiet PC with the narrower write-backs of section 10, now the default (same 3,000 frames, five runs each in turn):

| ms a frame | median | mean | worst 1% | spread of the run medians | times PES (median) |
|---|---|---|---|---|---|
| PES's own code | 1.235 | 1.619 | 2.73 | 1.232 to 1.250 | 1 |
| the layer before section 10 | 3.077 | 3.952 | 7.01 | 3.067 to 3.126 | 2.5 |
| the layer now | 2.869 | 3.729 | 6.52 | 2.840 to 2.924 | 2.3 |

### Where the default form's time over PES's lies

Before section 10; section 11 sorts the gap as it is now. From samples of the cycles. Of 2.3 ms a frame more than PES (mean):
- 1.8 ms is inside PES's functions (PES 1.31, default 3.14). The 30 functions below hold 0.72 of it; the rest is spread thinly.
- 0.45 ms more is outside them. Finding the function for a call through a table takes 0.44 ms (`pes_dispatch_lookup` 0.24, the
  runner's wrapper in front of it 0.19). `pes_match` has its own, shorter lookup (section 4), so this part is the runner's.

For each function: the instructions PES has and the ones ours compiles to, and two shares of ours, counted in the compiled code and
not timed. "Registers" are loads and stores of the saved registers and flags around calls; "16-byte moves" are copies of 16 bytes,
many of which are the same vector registers, so the two shares overlap. "Calls (table)" are the call instructions, and how many of
them look the function up.

| # | function | module (INF) | default ms | PES ms | over | instr PES | instr ours | register/flag traffic | 16-byte moves | calls (table) |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 0x140458B20 | match | 0.096 | 0.017 | 0.079 | 976 | 4053 | 50% | 36% | 95 (0) |
| 2 | 0x1407132D0 | math | 0.079 | 0.010 | 0.069 | 1426 | 9494 | 45% | 45% | 133 (21) |
| 3 | 0x140A92C80 | math | 0.091 | 0.040 | 0.051 | 44 | 75 | 28% | 15% | 0 (0) |
| 4 | 0x1423A53E0 | fox::anim | 0.047 | 0.005 | 0.043 | 153 | 863 | 39% | 6% | 8 (0) |
| 5 | 0x1415C30E0 | fox::anim | 0.093 | 0.054 | 0.039 | 225 | 483 | 11% | 35% | 0 (0) |
| 6 | 0x140A92D40 | math | 0.045 | 0.009 | 0.036 | 32 | 138 | 50% | 19% | 2 (0) |
| 7 | 0x1423BAEB0 | fox::anim | 0.051 | 0.017 | 0.035 | 281 | 871 | 41% | 18% | 4 (0) |
| 8 | 0x140A92DC0 | math | 0.056 | 0.027 | 0.030 | 45 | 76 | 17% | 18% | 0 (0) |
| 9 | 0x14212E490 | match::ai | 0.032 | 0.006 | 0.026 | 264 | 1041 | 51% | 37% | 21 (0) |
| 10 | 0x14239C240 | fox::anim | 0.028 | 0.003 | 0.025 | 684 | 2253 | 43% | 16% | 36 (0) |
| 11 | 0x140A90D80 | math | 0.025 | 0.002 | 0.023 | 76 | 175 | 45% | 26% | 1 (0) |
| 12 | 0x1404F8C70 | match::ai | 0.029 | 0.007 | 0.022 | 1032 | 3725 | 46% | 38% | 61 (0) |
| 13 | 0x140A8F7C0 | match | 0.025 | 0.004 | 0.021 | 23 | 75 | 49% | 28% | 4 (0) |
| 14 | 0x140439E50 | match | 0.026 | 0.005 | 0.021 | 44 | 261 | 39% | 9% | 8 (0) |
| 15 | 0x1423A2260 | fox::fox | 0.027 | 0.007 | 0.020 | 37 | 805 | 46% | 0% | 7 (2) |
| 16 | 0x140A715D0 | cobra::rd | 0.022 | 0.004 | 0.018 | 27 | 42 | 29% | 12% | 0 (0) |
| 17 | 0x1406F19F0 | math | 0.022 | 0.004 | 0.018 | 2795 | 16596 | 46% | 46% | 274 (44) |
| 18 | 0x14239B440 | fox::anim | 0.019 | 0.001 | 0.017 | 197 | 1486 | 46% | 0% | 10 (0) |
| 19 | 0x14046F260 | match | 0.020 | 0.005 | 0.015 | 43 | 260 | 38% | 12% | 8 (0) |
| 20 | 0x140A900E0 | match | 0.020 | 0.005 | 0.015 | 59 | 100 | 29% | 29% | 0 (0) |
| 21 | 0x1423A5750 | fox::anim | 0.020 | 0.006 | 0.015 | 123 | 295 | 43% | 1% | 4 (0) |
| 22 | 0x1406F9350 | math | 0.016 | 0.002 | 0.014 | 366 | 2591 | 47% | 46% | 48 (10) |
| 23 | 0x14239F210 | fox::fox | 0.016 | 0.004 | 0.012 | 446 | 2724 | 44% | 15% | 34 (0) |
| 24 | 0x1423BC840 | fox::anim | 0.015 | 0.006 | 0.009 | 1065 | 2241 | 17% | 4% | 3 (0) |
| 25 | 0x1406B7560 | match::anime | 0.012 | 0.003 | 0.009 | 782 | 6958 | 45% | 46% | 137 (32) |
| 26 | 0x1406EB030 | math | 0.012 | 0.003 | 0.009 | 49 | 159 | 56% | 37% | 8 (0) |
| 27 | 0x1423BA9D0 | fox::anim | 0.032 | 0.023 | 0.009 | 303 | 470 | 9% | 10% | 2 (0) |
| 28 | 0x141B16140 | cobra::And | 0.016 | 0.007 | 0.009 | 1020 | 5806 | 47% | 46% | 81 (11) |
| 29 | 0x140654E60 | match::ai | 0.010 | 0.001 | 0.009 | 440 | 1874 | 56% | 44% | 63 (0) |
| 30 | 0x140677700 | match::ai_selector | 0.010 | 0.002 | 0.009 | 907 | 4160 | 53% | 37% | 92 (0) |

- The large functions compile to 4 to 7 times PES's instructions, about half of them register and flag traffic (0x140458B20,
  0x1407132D0, 0x1406F19F0): the price of writing everything back around every call.
- The small leaf functions of `math` take 2.3 (0x140A92C80) and 2.1 (0x140A92DC0) times PES's time in the frame. Called alone in
  a loop (2 million chained calls) they take 1.35 and 1.5 times PES's cycles: 72 against 54, and 59 against 39. Called from a
  translated caller they take no longer. So passing the vector registers through the saved state costs them nothing to speak of.
  (An earlier version of this table gave 9 to 17 times. That was an error in the script that sorts PES's samples by function.)

## 1. What a translated function costs (read from the code)

A translated function works on a `PesState` in memory (`src/pes/translated/pes_state.hpp`): 16 registers, 16 vector registers and
five flags.

| PES | the layer in the old form (`clang++ -O1`) |
|---|---|
| a register | a load or a store in `PesState`; the compiler cannot keep it in a processor register over any call, and a memory access is a call |
| the flags | each compare or arithmetic instruction that something later reads writes its flags as bytes; a float compare tests for NaN and writes five |
| a read or write of 1 to 8 bytes | a call of `Read<N>` / `Write<N>` (never inlined): 25 / 21 instructions on the fast path. In `pes_match` the "region" is all of memory (`flat = 1`), so `Near` looks up one of 16 remembered spans and answers the address it was given |
| 16 bytes | `rd128` / `wr128`, a call of about 35 instructions; the value comes back in two general registers and is put together again |
| a vector instruction | load from `PesState`, the instruction itself, store to `PesState` |
| `CALL` | the return address written through `Write<8>`, then a call that takes the state |
| a call through a table | also `pes_dispatch_lookup`: a binary search over 75,841 addresses, **194 instructions** (counted over 65,536 random targets). `pes_match` put its own list in front of it (guarded functions in a `std::map`, four more comparisons): **339 instructions** together. Both are one lookup now, section 4 |

## 2. Five functions

Instructions executed for one call, callees included, the same inputs for every column, with the layer's own lookup at calls through
a table. All forms give PES's own result on 20,000 random inputs each (return value, the matrix written, the stack pointer, a kept
register).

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
- 0x1403FB410 stays at six times PES: about 194 of its 255 instructions are the one lookup of the call through a table. In
  `pes_match` that lookup is section 4's now.

## The new form, now the default

`tools/build_pes_layer.sh` builds it unless told `--by-lookup` (`pes-port-LayerBuild.md`, "The two forms of the library").

- A function's registers and flags are its own variables (`src/pes/translated/pes_regs.hpp`). What it changed is written back before
  a call and at its return, and read again after the call: all of it at a call through a table, only what the callee needs at a
  direct call (section 10). So it leaves what the old form leaves, whatever PES does with its registers.
- A read or write is a plain load or store at PES's address (`-DPES_IDENTITY_MEMORY`).
- Compiled with `-O2`.

`--by-lookup` is the old form: every access through `PesMem`, `-O1`. The generated text of the five functions of section 2 is the same
to the byte as before this work.

Checked: `translate_local_registers_test` translates functions that break the calling rule, compiles the old form and the new one
with and without plain memory, and compares registers, flags and memory. It fails when the write before a call, the read after it or
the write at the return is taken out. The heap and weather tests pass with both forms (their memory now lies at the addresses it
names). `native_replay check` with the default form ends at once with one line that says why.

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

A shorter form than writing everything needs each function's true inputs and outputs, found across the whole program. The counts
above are what that analysis has to get right. Section 10 does it, from the C++ the translator wrote rather than from PES's code.

## 4. Calls through a table: one lookup (on by default)

`apps/pes_match_dispatch.cpp` remembers what it answered for an address (`apps/pes_match_answered.hpp`): one probe of a table that
holds only what the match has called. Only the first call of an address walks the old chain. It changes no result, needs no switch,
and `pes_match_check` and `pes_match_emulate` build from the same files.

Three answers hold only while something holds (the sound listener or the menus not running, the stadium's light being worked out,
the nets of a start). They are asked at every call, before the table, and are never kept.

| per call of an address, in `pes_match` | before | now |
|---|---|---|
| instructions | 339 | 62 |

Cache lines of 64 bytes touched when a set of targets is called (computed from the 75,841 addresses; targets drawn in runs of eight
neighbours):

| targets called | binary search of the layer's table | the new table |
|---|---|---|
| 500 | 649 | 224 (16 KB) |
| 2,000 | 1,987 | 913 (64 KB) |
| 8,000 | 5,897 | 3,597 (256 KB) |

How many targets a match calls is not known. The other way considered, a remembered target at each call site checked by one compare,
is shorter when it hits. It was left out: the answers that change would have to be forgotten at every site (38,347 of them), and a
call through a virtual table with many classes would miss often (inferred).

Checked:
- `pes_match_calls_test`: every address of the layer's list keeps its own function, no other address has one.
- Once, outside the tests, with the program's real lookup files of before and after linked into one program: 75,851 addresses, asked
  again across the changes of the sound listener and the menus, give the same function. The only difference is one address that
  answers with a function returning 0, of which each of the two halves has its own copy. Four unknown addresses end with the same
  `untranslated` message and status.

Hooks, `--wrap` and `PES_REPLACE` act on the symbols the table points to and are untouched.

## 5. `--identity-memory`: whether memory lies at PES's address

**Why it does (read).**
- `pes_match`: `LoadState` maps every range of the state at its recorded address and ends the program if one is taken; the image's
  pages at 0x140000000; the heap and the system's arenas at fixed addresses; Windows' page of shared data. `SetUpCpu` gives
  `PesState` one region, all of memory from address 1 with offset 0, and no service, window, image or segment region. So the lookup
  itself already answers every address with itself.
- `pes_match_emulate`: the same files and the same set-up; the emulator is given the same pages (`uc_mem_map_ptr`).
- Windows: the ranges are reserved at the same addresses and a page is filled at its first touch by a fault handler
  (`src/os/fixed_memory_windows.cpp`); the program is linked far from the image. A plain load faults and goes on as the lookup's own
  load, which is one too.

**A read or write outside it.**

| the address | today | with `--identity-memory` |
|---|---|---|
| exactly 0, or in the upper half of the address space | a read gives 0, a write is dropped, without a word | fault: `pes_match` names the frame and the address and ends |
| any other that nothing is mapped at | fault, the same message | the same |

So only address 0 (and the upper half) differs. PES's own code faults there too, unless a handler of its own catches it (the layer
runs none). Each such access is therefore a place where the match's memory or the layer is not PES's, and has to be found.
Hand-written code, the models and the string instructions keep the lookup, and stay lenient.

**Finding them.** `PES_REFUSED=FILE` makes `pes_match` collect every access the lookup refuses, by address, width, direction and
calling code, with its count (`apps/pes_match_refused.hpp`). PES's start: none. Two whole matches: none until the match was taken
down, then 212 reads of 8 bytes at address 0 by CRI's sound library (0x1422EFE80, 0x1422F0CB8, 0x1422F0E0C), and the form with
plain loads ended there with a fault. **Mended**: these walk two lists named by a table at 0x143AAB720, which CRI's one-time setup
0x1422F0C40 fills. `pes_match` answers the sound itself, so that setup never ran. A match from a start of PES's own now has the
table's two pointers written (`apps/pes_match_boot.cpp`); the lists are empty, as PES's are at first. Since then: no refused
access in either match.

## 6. `-march`: what it brings, and what a PC has

The programs are given away, so `-march=native` (the owner's 5800X3D) is for measuring only.

| built with `--locals --identity-memory -O3` | five functions, executed | 651 functions in 11 units, instructions in the objects |
|---|---|---|
| nothing more (every x86-64 PC) | 44, 71, 613, 255, 433 | 152,128 |
| `-march=x86-64-v2` (SSE4.2) | 44, 71, 613, 255, 438 | 144,618 (-4.9%) |
| `-march=x86-64-v3` (AVX2, BMI2) | 43, 71, 613, 255, 434 | 139,731 (-8.2%) |
| `-march=native` | 43, 71, 613, 255, 434 | 140,114 |

- On the five functions no level brings anything. (What `-O3 -march=native` gained there in section 2 is `-O3`.)
- What gets shorter in the units is the copying of the registers around calls, in moves of 16 bytes (v2) and 32 bytes (v3) in place
  of 8. AVX alone on top of v2 and BMI alone add nothing.
- The fused multiply-add rounds once where PES rounds twice. No fused instruction appeared in those units or in `pes_native.cpp`
  even where allowed; every `-march` build still says `-ffp-contract=off`, as the hand-written functions do already.
- The translated float instructions are the old SSE forms. Next to 32-byte moves some Intel processors pay for that; the 5800X3D
  cannot show it (inferred).
- Steam's [hardware survey of November 2026](https://store.steampowered.com/hwsurvey/Steam-Hardware-Software-Survey-Welcome-to-Steam):
  SSE4.2 on 97.8% of players' PCs, AVX2 on 95.3%, BMI2 on 95.3%.

So nothing so far asks for more than the plain x86-64 build; `go2.sh` times the levels.

## The measurement scripts (`go1.sh` run, `go2.sh` not)

Two scripts in the lane's scratch folder, for a quiet PC. `go1.sh` gave section 0.
- `go1.sh`, about half an hour: builds of the branch's starting point, of the branch, and of the new form at -O2 and at -O3 with
  `-march=native`; the refused accesses; the stretch of 3,000 frames three times each; `perf stat` and `perf record` by function and
  by PES's module (modules inferred from the run-time type names); PES's own machine code on the stretch's state as the first bound;
  one whole match of each build, compared byte for byte.
- `go2.sh`, about 4 hours: the other flags and levels, five runs of each, three matches at once, the match of 26-12, byte equality
  of every build over a whole match, and five timed whole matches of the base and of the best form.

Both run `pes_match_emulate` for every build, the base included, whose `pes_match` cannot go on from a start of PES's own. Its
chain of lookups was longer than `pes_match`'s, so the gain of section 4 there overstates the one in `pes_match`. The first bound uses
`native_replay.cpp` on a capture of the running game: it cannot run a start of PES's own.

6.6 ms against 13 ms is **not explained**. One thing is in an old run's log: its first 6,000 frames took 30 s (5 ms a frame), the
next 6,000 took 76 s (13 ms), so the part of the match a median covers matters. The scripts split play from the rest, run three
matches at once and repeat the match of the 6.6.

## 7. Byte equality over whole matches (run, 29-12-26)

Every byte of every frame but the measured time and the commit, against the base (the branch's starting point, with its list of
addresses):

| build | 701-702, seed 3: 65,546 frames | 711-701, seed 5, teams from an EDIT folder: 81,635 frames |
|---|---|---|
| the branch (one lookup, layer as before) | equal | equal |
| `--locals --identity-memory`, -O2 | equal | equal |
| the same, -O3 -march=native | equal | equal |
| the branch's `pes_match`, no emulator in the program | equal | equal |

No run emulated a function. The branch's C++ suite: 431 of 431 passed.

Again on the head with `main` and the crests' branch `SceneEmblems` merged (the base: the same two, the branch's list of addresses, none
of SimSpeed's work): 701-702, seed 3, 65,999 frames, all five builds equal. C++ suite 433 of 433.

## 8. `pes_match` and a start of PES's own

`pes_match` refused a state made by `make_state.py` because the start's stand-ins (`apps/pes_match_boot*.cpp`,
`pes_match_no_graphics.cpp`) were built into `pes_match_emulate` alone. None of them needs the emulator, so both programs have them
now, and a match from such a state runs in `pes_match` (the table above).

**Making** the state still needs `pes_match_emulate`: PES's start reaches 8,840 functions the layer's list does not hold (8,523 in
PES's own code, 317 among the packer's), because the list was only ever grown from matches. Tried once: with those added (and what
they call, 11,138 addresses) the layer builds, after the translator was mended for a function entered behind the `ret` of its
chained chunk (0x14016D490). The next round of the start then ran into a piece of the packer's code that is not listed as PES's own
(0x1449B9EA4); the start stops there on purpose, for a person to decide. The growth was not kept.

## 9. Open

1. **PES's own code on a start of PES's own.** The bound above is from a capture of the running game. PES's code cannot run on our
   start states yet, because they call stand-ins for Windows that only `pes_match` has.
2. The two differences `pes_match_check` reports, in `0x140682770` (`line_places`) and `0x142112A50` (`keeper_save`). Both were
   reported the same way on 26-12, before this work.
3. The new form on Windows: one unit of 64 functions compiles; the whole library has not been built and no match has run in it.
4. Making a start state still needs `pes_match_emulate` (section 8).
5. A match saved from a start of PES's own lacks `imports.txt`, so it cannot be loaded as it is.
6. Speed, not started: the store-forwarding stall (write a vector register in one 16-byte store), -O3 and the instruction levels
   without `-march=native` (`go2.sh`), matches at once on 8 cores. PGO and LTO have since been tried (section 12).

## 10. Narrower write-backs around direct calls (on by default, not in `--by-lookup`)

A direct call stores only the registers its callee may read before writing, or writes on some paths only, and loads again only what
it may write. `tools/dev/translate/regsets.py` works these sets out from the generated C++. Calls through a table, wrapped, replaced
and packed functions move everything. That is 7% less time a frame (median 3.077 to 2.869 ms, mean 3.952 to 3.729, section 0).

**Its frames equal those of the layer without the sets** (main at 70f076637, built from a clean checkout). Every byte of every
frame was compared, except the measured time and the program's commit.

| whole match | frames | with the sets | with the sets and the filling |
|---|---|---|---|
| teams 701 v 702, seed 3 | 65,546 | all equal | all equal |
| a cup final with its entrance and ending ceremony, 711 v 701, seed 5 | 74,292 | all equal | not run |

No run had a refused memory access. "The filling" is `-DPES_REGS_POISON`, which fills every register a call skips with rubbish
during the call and checks it afterwards, so that a set which is wrong but harmless in this match would still stop it. None did. The
C++ suite, built on the layer with the sets, passes (438 of 438, 89 of them skipped for lack of game data).

`translate_local_registers_test` checks the rules for the sets on a made-up program; breaking any of four rules on purpose makes it fail.

Working out the sets adds about 10 s to a layer build.

## 11. Where the time over PES's lies now, by cause

Cycle samples of PES's own code and of the layer (with section 10) on the same 3,000 frames, each sample sorted by the kind of
instruction it hit and scaled to the measured means of section 0: **3.729 ms a frame against 1.619, 2.11 ms more**. The medians
differ by 1.63 ms. A sample can land an instruction or two late, so the split between neighbouring kinds is rough (inferred).

The first row belongs to the timing program, not to the game: `native_replay` looks a table call up the long way, `pes_match` has
the short lookup of section 4. In the game that row is nearer 0.1 ms (inferred from 62 instructions against 339), and the gap
nearer 1.75 ms.

Every figure under "could bring" is a guess made before anything here was tried. Since then, section 12 has tried the
trained build and inlining.

| cause | ms over PES | what could be done | could bring, ms | what it costs, and the risk |
|---|---|---|---|---|
| finding the function of a table call (timing program only) | 0.43 | give `native_replay` the lookup of section 4 | 0 in the game; about 0.35 off the measurement | small; only the timing program changes |
| saved registers stored and loaded at a function's entry and return | 0.37 | at a return, write only what some caller reads afterwards (section 10, the other way round) | 0.1 to 0.2 | medium: the same analysis turned round; a function called through a table still writes everything. A wrong set shows only where a match reaches it |
| the compiler's own spills to its stack (16 of PES's registers and 5 flags do not fit) | 0.31 | profile-guided build (train on a match, build again) | unknown, maybe 0.1 to 0.3 for the whole program | small to try; the library takes two builds and a match |
| saved registers around direct calls | 0.25 | inline small callees into callers | 0.1 to 0.2, with part of the call row | medium: wrapped and replaced functions have to stay apart; build time and size grow |
| memory reads and writes | 0.14 | leave out the return address written at each call | under 0.05 | unsafe: nothing here shows that the address is never read |
| branches | 0.12 | fewer tests for NaN and fewer flag branches | under 0.05 | small to medium |
| float arithmetic | 0.11 | none known; why it takes twice PES's time is not shown | little | - |
| integer work, flags worked out | 0.11 | nothing single | - | - |
| vector arithmetic, lane moves and shuffles (PES's code is SSE already, and wider vectors shortened only the register copies, section 6) | 0.10 | keep vector registers as one 16-byte value instead of two 8-byte halves | up to 0.1, and some spills | large: the text of every vector instruction changes |
| calls, returns, stack frames | 0.09 | inlining, as above | counted above | - |
| saved registers around table calls | 0.07 | know the possible targets of each call | under 0.05 | large, and a wrong target list is a silent error |
| hand-written code, libraries, the rest | 0.01 | - | - | - |

Across the rows: **writing the heaviest functions by hand** (`PES_REPLACE`). By hand, the five functions of section 2 came near PES's
instruction counts. Before section 10 the 30 heaviest functions held 0.72 ms of the 1.8 ms that PES's functions took longer in our
form. Each function costs its own work and a check against PES's own result, so this can stop after any one of them.

## 12. A layer trained on a match (tried, not used by a build unless asked)

Clang can build the layer with counters in it, have a match fill them, and then build it again, knowing from the counts what runs
often (profile-guided optimisation). This layer was trained on one match, 705 v 712 with seed 11, and checked on two others.

| layer | 701 v 702, seed 3 (65,546 frames) | cup final 711 v 701, seed 5 (74,292 frames) | C++ suite |
|---|---|---|---|
| trained | all equal | all equal | 438 of 438 pass, 89 of them skipped |
| trained, with ThinLTO | all equal, then a crash | all equal, then a crash | not run |

"Equal" is to the untrained layer, on every byte of every frame but its measured time and the program's commit.

Timed on a quiet PC, on the same 3,000 frames as section 0 (median, ms a frame): PES 1.271, the untrained layer 2.910, trained
2.554, trained with ThinLTO 2.245.

ThinLTO lets the compiler inline small functions across the library's files. Its first two matches ended in a segmentation fault while the match was being taken
down, because `pes_match` writes a jump over the entry of some functions when it starts, and an inlined copy never reaches the jump. With the hooks kept apart (below) that is over.

**Both forms were tried whole on 30-12-26**, at 1c4ddf126, against the usual form: 701 v 702 (65,546 frames), a cup final with an EDIT folder (74,292), three matches in one run (the
first 70,000 frames), and goal replays with every button held and ended by hand. Every frame was equal, and every match ended without a fault.

**It is the default for players.** `cmake --build build --target pes_match` builds the trained library with ThinLTO where `ld.lld` is installed, and the trained one
without it otherwise. It was off for a day: PES's own start (`pes_match_emulate`, run by `make_state.py`) failed on a fresh install, and the library was blamed.
The cause was unicorn 2.1.4, which `pip install unicorn` had put into that install; with 2.1.1 the start reaches the menu with the plain, the trained and the
ThinLTO library. A second fault was real and belonged to every form: PES's start recurses so deep that it needs about 8 MB of stack, all that Linux gives, and
the trained library's larger frames ran over when the game started it. `pes_match` now raises its limit to 64 MB. A library named with `GF_PES_FRAME_LAYER` is
taken as it is, so development keeps the quick form. Windows keeps the plain one.

### How it is used

The profile is in the repository, `tools/dev/translate/layer_profile.txt.xz` (1.2 MB), and is used when asked for:

```
tools/build_pes_layer.sh --exe PES_EXE --out DIR --profile tools/dev/translate/layer_profile.txt.xz
```

For each of the 20,895 functions that ran in the training match it holds its name (which is its address in PES), a checksum of the
shape of its code, how often each path ran, and which functions its calls through a table went to. It holds no code, data or text of
PES, and no paths of the PC it was made on.

A clang that cannot read the profile builds without it and says so in one line. A function that is new, or whose translation has
changed since the training, is built as it is without a profile (inferred).

The maintainer makes it again with one command, which takes about half an hour:

```
python3 tools/dev/translate/train_layer.py --exe PES_EXE --pes PES_FOLDER --state STATE_DIR --work DIR
```

`train_layer.py` has not been run as a whole yet. The committed file was made by the same steps in a script of the lane, from the code
before the merge of 29-12-26's half-time change.

### Hooks and inlining

`pes_match` takes functions of the library over in three ways. It defines some itself (291), it wraps some at link time (20,
`--wrap`), and when it starts it writes a jump over the entry of others (610: those `kWrittenAnew` lists and the scrambled
functions of the network's code, in `apps/pes_match_boot.cpp`).

The third way was not handled, in any form of the library, today's included:

- **Bypassed hooks.** The compiler inlines or drops small functions inside one file even without ThinLTO. In today's library 47
  patched functions can be reached from a caller that no longer calls them (48 counting one packed caller that cannot be checked).
  There PES's own code runs in place of ours. Whether a match gets to any of these calls is not known.
- **Registers not moved.** The narrower write-backs of section 10 treated a patched function like any other, so 623 call sites move
  only what PES's own body needs, not what our stand-in reads and writes. No compared match showed a difference.

Now `build_layer.py` reads the lists from the sources and the image, and builds each function `pes_match` takes over so that the
compiler cannot get round the hook. A patched one is never inlined, its callers learn nothing from its body, its entry has five
bytes of room for the jump, and calls to it move every register. Two checks fail loudly instead of leaving a hook idle:

- before `pes_match` is linked, `check_hooks.py` fails the build if the sources name a hook the library was built without;
- when `pes_match` starts, it refuses to write a jump into a function the library did not keep apart, whichever list named it.

The functions `PES_BOOT_SKIP` names (a tool for exploring PES's start) are known only when the program runs, so the library has to
be built with the same variable set.

To add a jump, add its line to `kWrittenAnew` as the others are written, `{0x<address>, pes_fn_<address>, <stand-in>},`, with the
weak declaration above. There is no second list to edit. The library has to be built again: building `pes_match` does that by
itself, unless `GF_PES_FRAME_LAYER` names a library already made, in which case the build of `pes_match` stops and says so. Only the
files the change touches are compiled again (inferred, not timed).

**Checked**, on the default form (no profile, no ThinLTO), against main at babbebda:

- `check_hooks.py` passes, and no call of a patched function is missing from a caller that can reach it, apart from one in a packed
  function, which cannot be checked.
- These give main's frames: 701 v 702 (65,546), the cup final (74,292), a match with all playing styles in every position, and one
  whose scenes are skipped.
- The C++ suite passes (438 of 438, 89 of them skipped for lack of game data).
- A match left in its middle and a second one started in the same run give main's frames too.

### A second match in one run

Every match of a run gets a seed of its own: the first the one asked for or the computer's clock, each further one the next number. `pes_match` prints it. So a
rematch is another match, as in PES. A first match is unchanged: 701 v 702 (65,546 frames) and a cup final (74,292) equal main's to the end.

Started alone with `--seed` and that number, a later match should be the same match again. What it took, and what is missing:

| what a match left behind | now |
|---|---|
| the clock the seeds are read from counts the frames since the run began | the seeding calls get the time at which the first match reached them |
| the program's random generator went on from where the first match left it | made anew from the match's seed before the teams are put |
| something not found | open |

With both, a rematch and the same match alone seed at the same distances with the same values, 30 calls each, and roll the same forms. The kick-off is the
same frame. Of two pairs, one had the ball and the men equal for all 453 frames looked at after the kick-off; in the other the men parted after 117 frames and the
ball after 183. So a match file can repeat a later match only by playing the matches before it.

An earlier version of this page said the seeds' clock was dealt with. It was not: that version changed the frame number around `0x141B34AD0`, which reads
no clock but turns the ticks it is given into milliseconds.

### What it costs to build

Measured once each on the same PC:

| | the layer today | trained | trained, with ThinLTO |
|---|---|---|---|
| the library | 163 MB | 175 MB | 508 MB |
| `pes_match` | 167 MB | 177 MB | 165 MB |
| linking `pes_match`, also after a change in `apps/` | 0.9 s | 0.9 s | 194 s |

With a ThinLTO cache, which the build keeps in `build/pes_layer/thinlto`: the first link takes 106 s and 2.4 GB of memory in one process, with four threads 205 s and 1.8 GB; after a
change in one file of `apps/` it is 5 s. From nothing to `pes_match`, twelve jobs: 8.3 minutes, 3.1 GB in the largest process, 2.9 GB on the disk.

### Other compilers

- **GCC:** the library is compiled with clang in any case, so the profile works for a program built with GCC. With ThinLTO the
  program has to be linked with lld (`-fuse-ld=lld`), which worked with GCC 16.
- **Older clang:** not tried, none is on this PC.
- **Windows:** one of the library's files compiled for Windows accepted the profile without a warning. Nothing was linked or run.
