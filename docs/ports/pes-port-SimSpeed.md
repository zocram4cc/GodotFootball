# SimSpeed: what a translated function costs, and the form that costs less

Where sections 0 to 8 write `--locals --identity-memory`, or "the new form", they mean what `tools/build_pes_layer.sh` now builds
by default. Those two flags no longer exist. "Today's" or "the old" form is what `--by-lookup` builds now.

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

A capture of the running game (not the match above), 3,000 frames, PES's code and the layer on the same memory
(`native_replay.cpp`, three runs):

| | ms a frame | times PES | instructions, whole process |
|---|---|---|---|
| PES's own code | 1.62 | 1 | 39 thousand million |
| the layer as before (with the program's wraps only) | 11.2 | 6.9 | 376 |
| `--locals --identity-memory -O3 -march=native` | 5.95 | 3.7 | 100 |

The default -O2 form runs these frames too; it was not timed on them. Memory afterwards: it, the -O3 form and the old layer all
differ from PES's code in the same 28 words, so the new form adds no difference. PES's code does not run on a start of PES's own (the Windows functions there are the program's stand-ins).

### Where the time goes

| build | functions holding 50% / 90% / 95% of the samples |
|---|---|
| base | 6 / 237 / 627 |
| -O2 form | 89 / 1,052 / 1,655 |
| -O3 -march=native form | 42 / 787 / 1,342 |

In base the top entries are the memory calls (`Read`, `Write`, `rd128`: about 45%) and `PesStandIn`. In the -O3 form they are
PES's functions: 0x140458B20 6.3%, 0x14212E490 4.1%, 0x1423BAEB0 2.5%; by module (inferred from run-time type names) math 15%,
match::ai 13%, match 12%, cobra::jobgraph 11%, fox::anim 7%. The new lookup itself: 1.8%. The files are in the lane's scratch
folder, `results/perf-*`.

### Against PES's own code, by module

The same capture and frames, instructions counted by sampling (every millionth), inside PES's functions only: PES 28 thousand
million, the default form 82, a ratio of 2.9. Module names are inferred from PES's run-time type names.

| module | PES, millions | default form, millions | times PES |
|---|---|---|---|
| math | 5,293 | 16,565 | 3.1 |
| fox::anim | 3,966 | 11,274 | 2.8 |
| match | 2,238 | 9,486 | 4.2 |
| cobra::jobgraph | 2,713 | 6,324 | 2.3 |
| match::ai | 2,113 | 6,100 | 2.9 |
| match::registry | 1,033 | 3,162 | 3.1 |
| cobra::And | 1,681 | 3,098 | 1.8 |
| fox::fox | 1,029 | 2,896 | 2.8 |

Counts by single function are not to be trusted yet: the compiler puts a small function's body into its caller, so the caller's
count holds the callee's work. The files are `results/floor-*` in the lane's scratch folder.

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
  every call and at its return, and all of it is read again after the call. So it leaves what the old form leaves, whatever PES does
  with its registers.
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

A shorter form than this one would need each function's true inputs and outputs, found across the whole program. The counts above
are what that analysis would have to get right.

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
   without `-march=native` (`go2.sh`), PGO and LTO, matches at once on 8 cores.
