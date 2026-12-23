# TranslatorGaps: what `gen_translated.py --whole` still leaves (23-12-26)

Branch `TranslatorGaps` from `3d6e1c05d`, worktree `<workdrive>/gf-TranslatorGaps`. CONFIRMED = read in the instructions, code or tool output; INF otherwise.

## 1. Data tables (Main's request, done first)
- `--whole` now follows pointer tables held in data: rip-relative operands into writable data, and image-relative displacements (`call [r10+rax*8+0x3449DB0]` at 1405E4460, `jmp [rax+r15*8+0x29B9B80]` at 1400BC853). CONFIRMED.
- Labels inside split bodies (a jump into the middle of a function) are emitted as that body entered by `goto`. CONFIRMED.
- The rest are `OBSERVED` roots in `gen_translated.py`, each with its reason.
- `whole2` (`<workdrive>/gf-TranslatorGaps-scratch/whole2`): 47,245 files, every called `pes_fn` has one, all 32 addresses of Main's two lists present. CONFIRMED.
- whole2 predates four later fixes (label rip operands, guard-bounded jump-table labels, split LEA, packer thunks); it lacks ~3,791 jump-table labels that failed to translate in it. Regenerate before relying on jump tables. No pass was run on the pushed tip (the last one took 1,603 s).

- Main's last eight: 1400C1660, 1400C15B0, 1400C18C0 are functions (rdata slots 1429B9DB8-1429B9E00 that no code addresses: roots). 1400BD605 (in 1400BD5C0), 1400BCBC8, 1400BCC0F (CRT chunks, pdata entry 1400BCB66) and 14008D6AA (in 14008D680) are labels, not starts; 1400BCB66 is a pdata entry of the split routine that 1400BC7F0's 8-entry table jumps into. All are rooted.

## 2. Instructions without semantics
The current output holds no `IN` and no `LODSD` (LODSD already has semantics, `xlate.do_string`); it holds `OUTSB` and `RDTSC` instead. CONFIRMED.

| Function | Instruction | Path from an in-scope function | What it is |
|---|---|---|---|
| 14016C140 | CPUID x13 | 141F9FB50 > ... > 14014F6D0 > 14016C140 (animation) | real; builds the vendor string (14016C186-14016C1C6) |
| 1422D2470 | CPUID, STMXCSR, LDMXCSR | 1422D2CC8 ~> 1422D30C8 > 1422D2B64 (audio); also boot | real; sets FTZ (bit 15), DAZ if SSE3 (leaf 1 ECX bit 0, 1422D24AD) |
| 1422D2544 | CPUID | 14149ABE0 > ... > 1422D2914 (boot) | real; same SSE3 probe, cached at 143AA0A90/98 |
| 1422D272C | LDMXCSR | 1422D2B64 (audio, boot) | real; restores the MXCSR 1422D2470 returned |
| 1403F7D20 | RDTSC | 140368D40 ~> 140368BA0 > 1403F2700 (animelayer8d) | real; `(tsc>>7)\|1` swapped into [rcx] when it is 1 (1403DB210 is a cmpxchg). Not repeatable |
| 141FEA890, 141FEB220 | PREFETCHW | pre-match, 141FEC020 | real; no effect |
| 1415A02EC | INT 0x29 | 14159F6D8 (animelayer9i) | real, not data: `__fastfail` after `IsProcessorFeaturePresent(0x17)` (1415A0308-1415A0313). Now a trap |
| 1440D2670 | IRETD | 1409180D0 (in-match menu) | data: 1409182F4 is its own switch table (read at 1440D26C3), a chunk chained below it. The body began there, so **every call trapped**. Now entered by `goto` and the table chunk is not decoded |
| 140A0DACF | OUTSB | none | data: not a function. 144082DC1 `lea rax,[rip-..]; lea rax,[rax+0x399E97D]` splits one address; the pass took the first half. Now sums them |

~> = address taken. Semantics added: PREFETCHW (ignored), INT 0x29 (trap), CPUID (this machine's answer, which is the captures' machine), RDTSC (host TSC), STMXCSR/LDMXCSR (the host thread's MXCSR, which `native_replay` loads from the capture). RDTSC makes GF's sim non-deterministic if it ever reaches a gameplay word (INF: it is a lock or once tag).

All nine real functions of this table re-translate with no `UNHANDLED` on the pushed tip, and 144082A40 no longer takes 140A0DACF. CONFIRMED (re-translated one by one).

## 3. Gap counts, before -> after
| kind | before (`whole`) | `whole2` | pushed tip |
|---|---|---|---|
| functions with an instruction without semantics | 10 | 11 | 0 of the 10 (checked one by one); whole-pass count not measured |
| jumps outside the set | 170 | 171 (177 sites) | INF: 171 - 3 packer thunks - 1 false function = 167; not measured |
| unbaked read-only reads / functions | 2,039 / 593 | 2,049 / 600 | unchanged by design (see 4) |

### The jumps by cause (whole2, `OUT-OF-RANGE` sites)
- 163 sites, packer body to packer body: opaque conditional branches. Left alone on purpose (following them gave 70,223 mostly-data functions, `tasks/22-12-26.md`). INF that all are dead.
- 3 sites, packer body to a plain thunk: 1443A3A60->140E4ABF0, 15B53FF50->141ED2480, 15B560A20->1419F7620, each `jmp <packer>` after int3 padding. Real tail calls. **Fixed** (the pass follows them).
- 1 site, 140A0DACF->13FF56B81: the false function of the split LEA. **Fixed**.
- 10 sites, 4 targets, real jumps into the middle of a split function whose decode does not reach the target: 14252E690->141EC3F21 (5, body 141EC3A20), 1400E0A94/B21/BA3->1400E0A3E (3, body 1400E09E0), 1400BCB66->1400BCE41 and ->1400BCE54 (2, body 1400BCABC). Translator's (pdata walk), **open**: they abort when reached.

## 4. Unbaked read-only reads
2,012 reads (of the pass's 2,049; the sweep covers files that name a rdata address), 584 functions, 1,012 addresses, 620 clusters. 2,010 are in `.rdata`, 2 in `.trace` (code). Table list below: "known bytes" is the span of the addresses the translator saw, NOT the table's extent, which is exactly what it cannot bound.

**Decision: map `.rdata` (0x14252F000, 0xE6C000 bytes) once from the user's `PES2021.exe`; declare no windows.** CONFIRMED:
- The install's on-disk `.rdata` (raw 0xE6BC00 bytes) differs from the unpacked image in 2 of 3,691 4 KiB pages, and in none of the read addresses.
- The loader exists: `PeImage::ReadSection` (`src/pes/exe.cpp`), and `src/pes/fixdemo_camera_rig.cpp:22,96-101` and `fixdemo_select.cpp:242` already map this exact range.
- Declared windows would mean hundreds of `ro_tables.json` rows, each with a hand-judged extent, and a wrong extent reads 0 silently.
- Cost: 14.4 MB once; no PES byte is committed.

Not implemented (runtime files are not mine). Exact change:
1. `pes_state.hpp`, `PesMem`: add `Window rdata;` (non-owning, `ro` only) and serve it in `find()` after `img`. Do NOT push it into `mem.img` per call: `img` owns vectors, and `pesworldrecord.cpp:444` copies its runs on every call.
2. The match runtime (where `PesMemory` is built, `src/sim/onthepitch/pesmemory.cpp`): load the section once with `ReadSection(0x14252F000, 0xE6C000, &buf)`, fail loudly if 0, set `mem.rdata` on every state; then replace the two fixdemo copies with it.
3. `native_replay` needs nothing (the capture holds the section).
4. The 2 `.trace` reads stay; declare those two as `ro_tables.json` rows if reached.

## Other changes
- `pdata.py` (not in my list; 3 lines): a range starting inside a switch table is not decoded.
- `gen_translated.py`: data tables, labels, roots, split LEA, packer thunks.
- `pes_state.hpp`: `#include <cpuid.h>` only.

## Checks, on `73fa30b24` (tip `eb99273b1` adds two `OBSERVED` addresses only; on it: `test_data_tables`, `test_vtable_tail_jump` 3, `check_pii` again, and the data-table rule on 1405E4460 (12 functions) and 1400BC7F0 (8 labels))
- `gen_translated.py --check`: 11,271 functions regenerate byte-identical. The committed layer is unchanged, nothing regenerated.
- `insn_check.py`: 604 forms, 430,330 states, 0 mismatching, 0 untested. New forms compared: CPUID, LDMXCSR, STMXCSR, PREFETCHW. RDTSC and INT 0x29 cannot be compared. LODSD has semantics but no in-scope or extra function holds it, so it has no form.
- Mutation run and reverted: LDMXCSR with `^ 0x8000` -> `MISMATCH ldmxcsr ... mxcsr ffa8 != 7fa8`.
- `test_data_tables` 3 (new), `test_switch_tables` 4, `test_tail_jump_loud` 10, `test_pdata_threads` 1, `test_gen_untracked` 3, `test_vtable_tail_jump` 3, `test_setcc_store` 2, `test_sse_forms` 4: all OK.
- `tools/check_pii.sh`: rc 0. The `extern/godot-cpp` symlink was replaced by an empty directory (git refuses it).
- Not run: game build, ctest, gate (Main gates).

## Next, in order
1. Regenerate `--whole` from the pushed tip and compile it (jump-table labels).
2. A `switch` in `xlate` for `jmp [base + idx*8 + table]`: own-body labels are whole copies of their body today.
3. `pdata` walk: follow a `jmp` into another chunk of the same function (the 4 open targets).
4. Map `.rdata` as above.

## Table list (read VA, readers)
| table VA | section | known bytes | readers |
|---|---|---|---|
| 140484360 | trace(code) | 1 | 140482DB0 |
| 1406D2E70 | trace(code) | 1 | 1406D2590 |
| 142543E2F | rdata | 1 | 1419E67D0 |
| 14254A8C8 | rdata | 2 | 140293EF0 |
| 14256EF53 | rdata | 1 | 14032DBD0 |
| 142570EF3 | rdata | 1 | 140335770 |
| 142572253 | rdata | 29 | 14033AAD0 14033ABF0 |
| 14257C1A6 | rdata | 1 | 140384880 |
| 14257C1C0 | rdata | 9 | 140384880 |
| 14257D24C | rdata | 5 | 140397990 |
| 14257DF28 | rdata | 1 | 1403A17C0 |
| 14257F738 | rdata | 25 | 1403AA9A0 |
| 142581CB0 | rdata | 1 | 1403B6260 |
| 1425820B0 | rdata | 1 | 1403B6260 |
| 1425824B0 | rdata | 1 | 1403B6260 |
| 1425828B0 | rdata | 1 | 1403B6260 |
| 142588220 | rdata | 1 | 1403D5190 |
| 142588A90 | rdata | 25 | 1403DA230 |
| 142588AC0 | rdata | 1 | 1403D58C0 1403D5A00 1403D5EC0 1403D6010 1403D6140 1403D62E0 +4 |
| 142588BC0 | rdata | 1 | 1403D5EC0 1403D6010 1403D6950 1403D6AB0 |
| 142588CC0 | rdata | 1 | 1403D5C30 1403D90F0 |
| 142588DC0 | rdata | 1 | 1403D90F0 |
| 142588EC0 | rdata | 1 | 1403D6480 1403D66F0 |
| 142588FC0 | rdata | 1 | 1403D66F0 1403D8E90 |
| 1425890C0 | rdata | 1 | 1403D8E90 |
| 1425891C0 | rdata | 1 | 1403D66F0 1403D8C30 |
| 1425892C0 | rdata | 1 | 1403D8C30 |
| 1425893C0 | rdata | 1 | 1403D8C30 1403D8E90 1403D90F0 |
| 1425894C0 | rdata | 1 | 1403DAD80 1403DAE90 1403DB040 |
| 14258C9C0 | rdata | 1 | 1403F5780 |
| 14258F8B0 | rdata | 1 | 140402660 |
| 1425A58D0 | rdata | 1 | 140497950 |
| 1425A6AB0 | rdata | 1 | 14049BD90 |
| 1425A7BA0 | rdata | 5 | 1404A1A20 |
| 1425A8728 | rdata | 5 | 1404A1230 |
| 1425AD594 | rdata | 1 | 1404CB2F0 |
| 1425AD5A8 | rdata | 1 | 1404CB2F0 |
| 1425ADA10 | rdata | 1 | 1404CB2F0 |
| 1425ADA40 | rdata | 1 | 1404CB0B0 1404CBE30 |
| 1425ADEB0 | rdata | 9 | 1404CD7B0 1404CDBA0 1404CE1F0 |
| 1425ADEE0 | rdata | 1 | 1404CD500 1404CDD00 1404CE020 |
| 1425ADFE8 | rdata | 1 | 1404CD500 1404CE020 |
| 1425AF1E0 | rdata | 33 | 1404CEB80 143F3D5F0 |
| 1425B2B18 | rdata | 1 | 1404D6B30 |
| 1425B3198 | rdata | 1 | 1404D64A0 |
| 1425C0BA0 | rdata | 1 | 1404EDC10 |
| 1425C0BD8 | rdata | 1 | 1404EDE40 |
| 1425C0D50 | rdata | 9 | 1404EE590 |
| 1425C4BD0 | rdata | 1 | 140507B90 |
| 1425CCC20 | rdata | 1 | 1405C8070 |
| 1425CFED0 | rdata | 1 | 14067A220 |
| 1425D0850 | rdata | 1 | 14069ACC0 |
| 1425D12F8 | rdata | 1 | 1406A2B40 |
| 1425D1324 | rdata | 9 | 1406A1170 1406A2300 |
| 1425D1358 | rdata | 1 | 1406A2F80 |
| 1425D1380 | rdata | 9 | 1406A14E0 1406A2B40 1406A3410 |
| 1425D14E4 | rdata | 1 | 1406A2920 |
| 1425D1570 | rdata | 1 | 1406A1170 |
| 1425D1FB0 | rdata | 1 | 1406A5820 |
| 1425D2530 | rdata | 9 | 1406A5890 1406A5930 |
| 1425D4400 | rdata | 9 | 1406A77C0 1406A77E0 |
| 1425DC370 | rdata | 1 | 1406AC4D0 1406AC660 1406AC7F0 1406AC990 1406ACB20 1406ACCB0 +16 |
| 1425DD930 | rdata | 17 | 1406CE820 1406D01D0 |
| 1425DD960 | rdata | 1 | 1406D2590 |
| 1425E5160 | rdata | 1 | 140712250 |
| 1425E51E0 | rdata | 1 | 140712250 |
| 1425E5200 | rdata | 1 | 14070E610 14070F990 140711D80 140714AD0 |
| 1425E5260 | rdata | 1 | 140712250 |
| 1425E52C0 | rdata | 1 | 14070AB60 14070C6F0 140711D80 140712250 |
| 1425E52E0 | rdata | 1 | 140712250 |
| 1425E5300 | rdata | 1 | 14070E610 14070F990 140711D80 140712250 140714AD0 |
| 1425E5320 | rdata | 1 | 140712250 |
| 1425E5340 | rdata | 1 | 140712250 |
| 1425E5360 | rdata | 1 | 140712250 |
| 1425E5380 | rdata | 1 | 14070E610 14070F990 140711D80 140714AD0 |
| 1425E54A0 | rdata | 1 | 140712250 |
| 1425E5500 | rdata | 1 | 14070AB60 14070C6F0 140711D80 |
| 1425E5520 | rdata | 1 | 140712250 |
| 1425E5580 | rdata | 1 | 14070AB60 14070C6F0 140711D80 140712250 |
| 1425E55A0 | rdata | 1 | 140712250 |
| 1425E55C0 | rdata | 1 | 140712250 |
| 1425E55E0 | rdata | 1 | 140712250 |
| 1425E5620 | rdata | 1 | 140712250 |
| 1425E56C0 | rdata | 1 | 14070AB60 14070C6F0 140711D80 |
| 1425E5700 | rdata | 1 | 14070AB60 14070C6F0 140711D80 |
| 1425E5D00 | rdata | 65 | 140728420 140728D60 |
| 1425E5F50 | rdata | 5 | 14072D5A0 |
| 1425E5F68 | rdata | 21 | 14072D5A0 |
| 1425E5F90 | rdata | 69 | 14072D260 14072D5A0 |
| 1425E5FF0 | rdata | 5 | 14072D260 |
| 1425E6010 | rdata | 5 | 14072D260 |
| 1425E6040 | rdata | 17 | 14072D260 |
| 1425E67F0 | rdata | 33 | 1407415F0 143FBA1C0 14401D7E0 |
| 1425E6960 | rdata | 9 | 1407438C0 |
| 1425E6CE0 | rdata | 1 | 140745030 1407457E0 140747210 1407476C0 |
| 1425E6F40 | rdata | 17 | 14074A3E0 |
| 1425E70C0 | rdata | 1 | 14074A3E0 |
| 1425E7250 | rdata | 1 | 140757FB0 |
| 1425E7280 | rdata | 1 | 140757FB0 |
| 1425E72B0 | rdata | 1 | 140757FB0 |
| 1425E74E8 | rdata | 1 | 140757FB0 |
| 1425E7590 | rdata | 1 | 14074E290 140755C50 |
| 1425E75E0 | rdata | 1 | 140757FB0 |
| 1425E7600 | rdata | 1 | 14074E290 140751660 140751870 140751BC0 140759DC0 |
| 1425E7708 | rdata | 321 | 140761890 140763560 |
| 1425E7870 | rdata | 9 | 140752A40 |
| 1425E78A0 | rdata | 1 | 140764760 |
| 1425E8790 | rdata | 1 | 140772BB0 |
| 1425E88D0 | rdata | 1 | 140773410 |
| 1425E8980 | rdata | 17 | 1407743F0 |
| 1425E8B50 | rdata | 1 | 1407743F0 |
| 1425E8F50 | rdata | 9 | 140774A80 1407755D0 |
| 1425E91D0 | rdata | 1 | 140781FC0 |
| 1425E9860 | rdata | 65 | 140787600 140787850 |
| 1425EC130 | rdata | 1 | 1407D9F90 |
| 1425EC290 | rdata | 1 | 1407D8A70 |
| 1425EC418 | rdata | 25 | 1407DA3C0 |
| 1425EC5C8 | rdata | 9 | 1407DA3C0 |
| 1425EC608 | rdata | 9 | 1407DA3C0 |
| 1425EF1A0 | rdata | 1 | 14081EC50 |
| 1425EF1E8 | rdata | 1 | 14081E460 |
| 1425EF220 | rdata | 1 | 14081E270 |
| 1425EF270 | rdata | 1 | 14081E270 |
| 1425EF2B8 | rdata | 5 | 14081E2F0 |
| 1425EF2E8 | rdata | 1 | 14081E2F0 |
| 1425EF310 | rdata | 1 | 14081E960 |
| 1425EF4F0 | rdata | 1 | 14081FC20 14081FEE0 |
| 1425EFBF0 | rdata | 1 | 140842D20 |
| 1425EFDD0 | rdata | 5 | 140845BF0 |
| 1425EFF18 | rdata | 5 | 140845BF0 |
| 1425EFF40 | rdata | 9 | 140845BF0 |
| 1425F1050 | rdata | 9 | 140845BF0 |
| 142607640 | rdata | 1 | 140865B30 |
| 142609C70 | rdata | 21 | 1408821E0 |
| 14260B720 | rdata | 33 | 1408A1A70 |
| 142615B23 | rdata | 1 | 1408D4890 |
| 142615B3B | rdata | 1 | 1408D48F0 |
| 142615B63 | rdata | 1 | 1408D48F0 |
| 142616FEC | rdata | 1 | 1408DA570 |
| 142617168 | rdata | 1 | 1408DB760 |
| 142617183 | rdata | 17 | 1408DB0E0 |
| 1426171A4 | rdata | 1 | 1408DBAA0 |
| 1426179D4 | rdata | 1 | 1408DC480 |
| 142618ED0 | rdata | 5 | 1408E66E0 1408E7080 |
| 1426197E8 | rdata | 1 | 1408E9150 1408E9B80 |
| 142619D98 | rdata | 17 | 1408EB3F0 1408EB620 |
| 142619F80 | rdata | 1 | 1408ED310 |
| 142619FB8 | rdata | 1 | 1408ED310 |
| 142619FF0 | rdata | 17 | 1408EBEF0 |
| 14261A028 | rdata | 1 | 1408ED5C0 1408ED980 |
| 14261B310 | rdata | 1 | 1408F1E70 |
| 14261DE50 | rdata | 1 | 1408F48E0 1408F5410 1408F5580 |
| 14261FDC0 | rdata | 1 | 1408F88D0 |
| 142621500 | rdata | 1 | 1440CB6E0 |
| 142624020 | rdata | 1 | 140907960 |
| 1426244B0 | rdata | 1 | 140907960 |
| 142624D50 | rdata | 1 | 140909FB0 14090A3A0 |
| 142624D80 | rdata | 1 | 140909D70 140909EA0 |
| 142625370 | rdata | 1 | 14090AB30 |
| 142625930 | rdata | 1 | 14090B3F0 |
| 142627D20 | rdata | 1 | 14090ECA0 |
| 142627EC0 | rdata | 1 | 14090EFB0 14090F160 |
| 142627ED8 | rdata | 1 | 14090EFB0 14090F160 |
| 142627F00 | rdata | 9 | 14090EFB0 14090F160 |
| 142628E80 | rdata | 17 | 140911F20 |
| 142629E60 | rdata | 9 | 1409156D0 |
| 14262AB90 | rdata | 1 | 140913E50 |
| 14262ABF0 | rdata | 1 | 1409138A0 |
| 14262AC50 | rdata | 1 | 140913A50 |
| 14262ACB0 | rdata | 1 | 140913500 |
| 14262AD10 | rdata | 1 | 140913C80 |
| 14262C188 | rdata | 1 | 140918AB0 |
| 14262D9F0 | rdata | 9 | 14091AFD0 14091B110 14091B240 14091B8A0 14091BB50 14091BDE0 |
| 142633DF0 | rdata | 1 | 1409445A0 |
| 1426402C0 | rdata | 1 | 140A115A0 |
| 142642E60 | rdata | 1 | 140A3DC40 |
| 142653880 | rdata | 25 | 140A88C00 140A88C30 |
| 14267A5E0 | rdata | 1 | 140AD5960 140AD6270 |
| 14267A618 | rdata | 1 | 140AD5960 140AD6270 |
| 14267A638 | rdata | 1 | 140AD5960 140AD6270 |
| 14267A658 | rdata | 1 | 140AD5960 |
| 14267A680 | rdata | 1 | 140AD5960 |
| 14267A6A8 | rdata | 1 | 140AD5960 |
| 1426CBAF8 | rdata | 21 | 140BEB330 |
| 1427AE370 | rdata | 5 | 140E26690 140E267B0 |
| 1427AE3B8 | rdata | 1 | 140E264B0 |
| 1427AE3F8 | rdata | 1 | 140E26960 |
| 1427AE490 | rdata | 5 | 140E26690 |
| 1427AEDE0 | rdata | 1 | 140E2B0A0 |
| 1427AEF70 | rdata | 1 | 140E2B0A0 |
| 1427AF010 | rdata | 13 | 140E2B430 |
| 1427AF034 | rdata | 1 | 140E2B300 |
| 1427AFD90 | rdata | 29 | 140E2D980 140E2E130 |
| 1427B0AA3 | rdata | 1 | 140E313F0 |
| 1427B0D50 | rdata | 9 | 140E31240 |
| 1427B2212 | rdata | 2 | 140E35320 |
| 1427B2268 | rdata | 1 | 140E35750 |
| 1427B3070 | rdata | 1 | 140E3C280 |
| 1427B3090 | rdata | 1 | 140E3C490 140E3D9A0 140E46B50 |
| 1427B4080 | rdata | 1 | 140E41880 |
| 1427B5108 | rdata | 1 | 140E488E0 |
| 1427B6660 | rdata | 10 | 140E51650 |
| 1427C64C0 | rdata | 1 | 140E82170 |
| 1427CDB30 | rdata | 17 | 140E910B0 |
| 142881A5E | rdata | 1 | 14118EB40 |
| 1428B07C0 | rdata | 1 | 14121ADE0 |
| 1428B0DB0 | rdata | 1 | 14121E200 |
| 1428B1250 | rdata | 1 | 141220760 |
| 1428B14F8 | rdata | 1 | 141222A10 |
| 1428B17A0 | rdata | 1 | 141224DF0 |
| 1428B1AA8 | rdata | 1 | 1412270C0 |
| 1428E6CE0 | rdata | 5 | 141337330 1413376A0 |
| 142924F30 | rdata | 9 | 1413AC4A0 |
| 142944330 | rdata | 1 | 1414139C0 |
| 14294F428 | rdata | 1 | 141446EB0 |
| 14294F463 | rdata | 1 | 141446590 |
| 14294F48B | rdata | 1 | 141446590 |
| 14294F524 | rdata | 1 | 141446380 |
| 14294F53C | rdata | 1 | 141446380 |
| 14294F58C | rdata | 1 | 141446C30 |
| 14294F5AC | rdata | 1 | 141446C30 |
| 14294F5C4 | rdata | 9 | 141446C30 |
| 14294F5E8 | rdata | 1 | 141446380 |
| 14294F618 | rdata | 1 | 141447820 |
| 142951C70 | rdata | 1 | 14144E620 |
| 142952DA0 | rdata | 9 | 141452A70 141452AE0 |
| 14295702C | rdata | 1 | 1414538D0 |
| 142957C30 | rdata | 9 | 1414555F0 |
| 14295A31C | rdata | 1 | 14146F0E0 |
| 142962320 | rdata | 1 | 141482040 |
| 142963470 | rdata | 1 | 141485970 |
| 1429634A0 | rdata | 1 | 141485970 |
| 142963608 | rdata | 1 | 1414879D0 |
| 142963630 | rdata | 1 | 1414879D0 |
| 1429636A0 | rdata | 1 | 141486DE0 |
| 1429636C8 | rdata | 1 | 141486DE0 |
| 142963710 | rdata | 1 | 141486C50 |
| 142963738 | rdata | 1 | 141486C50 |
| 142963DD0 | rdata | 1 | 141487170 |
| 142963E00 | rdata | 1 | 141487170 |
| 142967410 | rdata | 1 | 1414934C0 |
| 142967428 | rdata | 1 | 1414934C0 |
| 142967440 | rdata | 1 | 1414934C0 |
| 142967458 | rdata | 1 | 1414934C0 |
| 14296ADC0 | rdata | 1 | 1414A19A0 1414A1A40 |
| 142977C50 | rdata | 1 | 1414B7710 |
| 1429786B0 | rdata | 1 | 1414BDDB0 |
| 1429786D4 | rdata | 1 | 1414BDDB0 |
| 142979080 | rdata | 1 | 1414C0300 |
| 1429791B0 | rdata | 5 | 1414C01C0 |
| 1429791F0 | rdata | 1 | 1414C0460 |
| 142979300 | rdata | 1 | 1414C0D70 |
| 1429798B0 | rdata | 1 | 1414C6410 |
| 142979940 | rdata | 9 | 1414C90F0 1414C9270 |
| 142979AC0 | rdata | 5 | 1414C98C0 |
| 142979EB8 | rdata | 1 | 1414CFBC0 |
| 142979F38 | rdata | 17 | 1414CAC20 |
| 14297A818 | rdata | 35 | 140E26530 |
| 14297B021 | rdata | 1 | 141E9DC70 |
| 14297BD10 | rdata | 5 | 1414E2120 |
| 14297D0B8 | rdata | 17 | 1414F6E20 |
| 14297D0E0 | rdata | 1 | 1414F6E20 |
| 14297D240 | rdata | 17 | 1414F5120 1414F6E20 |
| 14297D268 | rdata | 9 | 1414F7E80 |
| 14297D290 | rdata | 1 | 1414F7E80 |
| 14297E3E0 | rdata | 1 | 141500EF0 141503610 |
| 14297E438 | rdata | 5 | 1415041A0 |
| 14297EB90 | rdata | 17 | 14150C930 |
| 14297EBB8 | rdata | 1 | 14150C930 |
| 14297FAD0 | rdata | 9 | 141513640 |
| 14297FB80 | rdata | 13 | 1415092B0 |
| 142980220 | rdata | 5 | 1415111C0 |
| 142980250 | rdata | 5 | 1415111C0 |
| 1429803F0 | rdata | 1 | 144ADE780 |
| 142980CF8 | rdata | 17 | 141518060 |
| 142980F20 | rdata | 5 | 14152EE10 |
| 142981280 | rdata | 5 | 141531880 |
| 142984D30 | rdata | 1 | 14153AF00 |
| 142984F60 | rdata | 4 | 14153B790 |
| 142986E70 | rdata | 1 | 14154CE40 |
| 142987B78 | rdata | 1 | 141554CF0 |
| 142987B98 | rdata | 1 | 141554CF0 |
| 142988338 | rdata | 17 | 14155D5C0 |
| 142988360 | rdata | 1 | 14155D5C0 |
| 142988D00 | rdata | 5 | 141553890 |
| 142988D30 | rdata | 5 | 141553890 |
| 142988D80 | rdata | 21 | 141553890 |
| 14298C0B0 | rdata | 17 | 14157C6C0 |
| 14298E170 | rdata | 1 | 1415805B0 |
| 14298E240 | rdata | 1 | 141583C50 |
| 14298E330 | rdata | 1 | 141582350 |
| 14298E480 | rdata | 1 | 141583430 |
| 14298E4D0 | rdata | 1 | 141583530 |
| 14298E550 | rdata | 1 | 141583630 |
| 14298E630 | rdata | 1 | 141583330 |
| 14298E6B0 | rdata | 1 | 141583190 |
| 14298E760 | rdata | 1 | 141581670 |
| 14298E788 | rdata | 1 | 141581770 |
| 14298ED80 | rdata | 1 | 141582550 |
| 14298EF48 | rdata | 17 | 141582550 |
| 14298EF78 | rdata | 1 | 141582550 |
| 14298EFB0 | rdata | 1 | 141581270 |
| 14298F120 | rdata | 1 | 141581170 |
| 14298F180 | rdata | 1 | 141581DF0 |
| 14298F290 | rdata | 1 | 141581CF0 |
| 14298F320 | rdata | 1 | 141583EF0 |
| 14298F490 | rdata | 1 | 141584190 |
| 14298F600 | rdata | 1 | 141584090 |
| 14298F660 | rdata | 1 | 141585760 |
| 14298F7F0 | rdata | 1 | 141585660 |
| 14298F830 | rdata | 1 | 141585B70 |
| 14298F9E0 | rdata | 1 | 1415859D0 |
| 14298FB50 | rdata | 1 | 141582BD0 |
| 14298FD78 | rdata | 17 | 141582BD0 |
| 14298FDA8 | rdata | 1 | 141583040 |
| 14298FDE0 | rdata | 1 | 141583730 |
| 14298FE40 | rdata | 1 | 1415843B0 |
| 142990068 | rdata | 17 | 1415843B0 |
| 1429900A0 | rdata | 1 | 141580730 |
| 1429901D0 | rdata | 17 | 141580730 141584FE0 |
| 1429902C8 | rdata | 25 | 141584FE0 |
| 142990300 | rdata | 1 | 141581A10 |
| 142990420 | rdata | 1 | 141584820 |
| 142990508 | rdata | 25 | 141584820 |
| 142990540 | rdata | 1 | 141581870 |
| 1429908C0 | rdata | 1 | 141580A50 |
| 142990A88 | rdata | 17 | 141580A50 |
| 142990AB8 | rdata | 1 | 141580A50 |
| 142992520 | rdata | 1 | 1415954B0 |
| 142993A00 | rdata | 9 | 1415A1AD4 |
| 142995620 | rdata | 1 | 1415A9DE8 |
| 142997140 | rdata | 1 | 140001000 |
| 142998000 | rdata | 9 | 14000C020 |
| 14299A760 | rdata | 1 | 140023560 |
| 14299A880 | rdata | 1 | 140023B40 140023B54 |
| 14299AC58 | rdata | 1 | 1400254A0 1400254B7 |
| 14299DC10 | rdata | 7 | 140044850 |
| 14299F498 | rdata | 1 | 14005C990 |
| 14299F7E0 | rdata | 1 | 14004E410 |
| 1429A5E80 | rdata | 1 | 14005C990 |
| 1429A5FC0 | rdata | 1 | 14005C990 |
| 1429A6060 | rdata | 1 | 14005C990 |
| 1429AB8AC | rdata | 1 | 140069270 |
| 1429AC500 | rdata | 1 | 140075E10 14007ADC0 |
| 1429AD4C0 | rdata | 1 | 140093150 |
| 1429ADB60 | rdata | 1 | 1400980C0 140098370 |
| 1429ADBC0 | rdata | 1 | 140098D90 |
| 1429B7220 | rdata | 1 | 1400B7940 |
| 1429B72A0 | rdata | 1 | 1400B0090 1400B7810 |
| 1429B9760 | rdata | 1 | 1400BB310 |
| 1429B9C40 | rdata | 1 | 1400C17B0 |
| 1429B9E00 | rdata | 1 | 1400C38C0 |
| 1429BD240 | rdata | 1 | 1400E6360 1400E6520 |
| 1429BD7A0 | rdata | 3 | 1400EC280 143D23DF0 |
| 1429BD97A | rdata | 1 | 1400EC280 1400EC620 |
| 1429BDAFA | rdata | 1 | 1400EC470 |
| 1429BDC40 | rdata | 1 | 1400EC3E0 |
| 1429BDF80 | rdata | 1 | 1400EE520 |
| 1429BE401 | rdata | 1 | 1400F184A 140101B10 140102CD0 |
| 1429BEA60 | rdata | 1 | 140101B10 |
| 1429BF2C0 | rdata | 1 | 1400FBF50 |
| 1429C8510 | rdata | 1 | 1401061B0 |
| 1429C9180 | rdata | 1 | 140110500 |
| 1429C97C4 | rdata | 1 | 140113790 140113890 140113EA0 |
| 1429C97E0 | rdata | 1 | 140113660 |
| 1429C9B20 | rdata | 1 | 140113790 140113890 |
| 1429C9E60 | rdata | 1 | 140113790 140113890 |
| 1429CA360 | rdata | 3 | 143D26F70 |
| 1429CA3D8 | rdata | 41 | 143D26F70 |
| 1429CA940 | rdata | 1 | 140118670 |
| 1429CAA40 | rdata | 1 | 140118670 |
| 1429CAB40 | rdata | 1 | 140118670 |
| 1429CACE0 | rdata | 1 | 140118670 |
| 1429CAF20 | rdata | 1 | 14011CE60 14011DF00 140121040 140122170 |
| 1429CCE80 | rdata | 1 | 14012A030 14012A060 14012A0A0 14012A630 1401309A0 140130FB0 +1 |
| 1429CCFA0 | rdata | 1 | 14012AD20 14012ADBA |
| 1429CD040 | rdata | 1 | 14012AD20 14012ADBA |
| 1429CD3C0 | rdata | 1 | 14012D9C0 |
| 1429CDA40 | rdata | 1 | 140130C50 |
| 1429CF118 | rdata | 1 | 14013B4A0 |
| 1429CF150 | rdata | 1 | 14013B6B0 |
| 1429CF9C0 | rdata | 1 | 1401400D0 |
| 1429CFA80 | rdata | 1 | 1401407D0 |
| 1429CFB40 | rdata | 1 | 140140E10 |
| 1429CFDA0 | rdata | 1 | 140147690 |
| 1429CFE58 | rdata | 1 | 140147720 |
| 1429D0494 | rdata | 1 | 14014CA60 |
| 1429D0840 | rdata | 1 | 14014EF70 |
| 1429D0860 | rdata | 9 | 14014FA80 |
| 1429D08C0 | rdata | 25 | 14014FA80 14014FEC0 |
| 1429D08F0 | rdata | 17 | 14014FEC0 140150980 |
| 1429D0940 | rdata | 17 | 140150980 140150AB0 |
| 1429D1A80 | rdata | 1 | 140154DF0 |
| 1429D1C00 | rdata | 1 | 140159B90 |
| 1429D1DE0 | rdata | 1 | 140156C30 140157800 140159C50 |
| 1429D1E60 | rdata | 1 | 140156C30 |
| 1429D2020 | rdata | 1 | 140157BD0 |
| 1429D2400 | rdata | 1 | 140158250 |
| 1429D2CC0 | rdata | 1 | 140161600 |
| 1429D2DC0 | rdata | 1 | 140161CB0 |
| 1429D3060 | rdata | 1 | 140162240 |
| 1429D3320 | rdata | 29 | 140163500 1401635E0 140163960 140163A60 |
| 1429D359C | rdata | 1 | 140165D60 |
| 1429D3978 | rdata | 1 | 14016A790 |
| 1429D3990 | rdata | 1 | 14016A8C0 |
| 1429D3BF0 | rdata | 9 | 14016C140 |
| 1429D3C30 | rdata | 1 | 14016C140 |
| 1429D3C88 | rdata | 1 | 14016C140 |
| 1429D3F80 | rdata | 1 | 14016CD90 |
| 1429D3FC0 | rdata | 1 | 14016CEA0 |
| 1429D4280 | rdata | 13 | 14016EC30 |
| 1429D4C60 | rdata | 1 | 14017D620 |
| 1429D5298 | rdata | 1 | 1401814A0 |
| 1429D5408 | rdata | 1 | 140184DB0 |
| 1429D5440 | rdata | 1 | 140184DB0 |
| 1429D5478 | rdata | 1 | 140185250 |
| 1429D54E8 | rdata | 1 | 140185250 |
| 1429D5558 | rdata | 1 | 140185E60 |
| 1429D5860 | rdata | 1 | 14018AFE0 |
| 1429D5E40 | rdata | 1 | 1401901F0 140190260 1401902D0 140190350 |
| 1429D5FA0 | rdata | 1 | 140190B30 |
| 1429D6888 | rdata | 9 | 140195950 |
| 1429D6948 | rdata | 9 | 140195B40 |
| 1429D6978 | rdata | 1 | 140196670 |
| 1429D7630 | rdata | 1 | 1401A7DB0 |
| 1429D8160 | rdata | 9 | 1415B2A50 1415B40F0 |
| 1429D8210 | rdata | 1 | 1415B3A50 1415B4D40 |
| 1429D8310 | rdata | 1 | 1415B4D40 |
| 1429D8510 | rdata | 1 | 1415B4D40 |
| 1429D8590 | rdata | 1 | 1415B4D40 |
| 1429D865D | rdata | 4 | 1415B4A30 1415B58A0 |
| 1429D8B80 | rdata | 1 | 1415B4D40 |
| 1429D8C00 | rdata | 1 | 1415B4D40 |
| 1429E44D0 | rdata | 1 | 1416035D0 |
| 1429EDB40 | rdata | 1 | 14164D010 |
| 1429EF320 | rdata | 1 | 141654D10 |
| 1429F0058 | rdata | 1 | 141657060 |
| 1429F0468 | rdata | 1 | 141658760 |
| 1429F0E38 | rdata | 1 | 14165AFB0 |
| 142A13340 | rdata | 1 | 1417003D0 |
| 142A195F8 | rdata | 1 | 141732690 |
| 142A19620 | rdata | 9 | 141732690 |
| 142A66DFF | rdata | 1 | 141F2FCF0 |
| 142A83050 | rdata | 29 | 14195C710 |
| 142A83250 | rdata | 29 | 14195C830 |
| 142A85400 | rdata | 9 | 1419640E0 1419E67D0 141A0E940 141A11D90 141A46190 1423D6AF0 |
| 142A85430 | rdata | 9 | 1419640E0 |
| 142A8544C | rdata | 9 | 1419640E0 |
| 142A8F9A0 | rdata | 9 | 1419B7890 |
| 142A903D7 | rdata | 1 | 1419B7700 |
| 142A903EB | rdata | 1 | 1419B7700 |
| 142A90407 | rdata | 1 | 1419B7700 |
| 142A9041F | rdata | 1 | 1419B7700 |
| 142A90CD0 | rdata | 9 | 1419B8320 |
| 142A90D10 | rdata | 1 | 1419E67D0 141A08DD0 141A0C3C0 |
| 142A92A04 | rdata | 1 | 1419CA0A0 |
| 142A9304C | rdata | 13 | 1419CBBE0 141A04750 |
| 142A9306C | rdata | 1 | 1419CBBE0 |
| 142A947C0 | rdata | 81 | 1419DB1D0 |
| 142A95698 | rdata | 3 | 1419DB1D0 1419DB2E0 |
| 142A9799F | rdata | 1 | 1419E67D0 |
| 142A979B3 | rdata | 1 | 1419E67D0 |
| 142A979E0 | rdata | 1 | 1419E67D0 |
| 142A97B90 | rdata | 1 | 1419E8C80 |
| 142A9B470 | rdata | 1 | 1419FBEF0 |
| 142A9CC94 | rdata | 1 | 141A08DD0 |
| 142A9CCBC | rdata | 1 | 141A08DD0 141A11D90 |
| 142A9D087 | rdata | 2 | 141A0C3C0 |
| 142A9D0A0 | rdata | 1 | 141A0C3C0 |
| 142A9D120 | rdata | 1 | 141A0C3C0 |
| 142A9E420 | rdata | 1 | 141A11D90 |
| 142AAB6E8 | rdata | 49 | 141A881F0 |
| 142AABC58 | rdata | 49 | 141A881F0 |
| 142AABDD8 | rdata | 49 | 141A881F0 |
| 142AAC198 | rdata | 49 | 141A881F0 |
| 142AAC438 | rdata | 49 | 141A881F0 |
| 142AB6B90 | rdata | 1 | 141AD9220 |
| 142ABEE40 | rdata | 1 | 141B19840 |
| 142ABEE90 | rdata | 1 | 141B19840 |
| 142AC0204 | rdata | 6 | 141B36230 |
| 142AC02D8 | rdata | 1 | 141B36230 |
| 142AC5CC0 | rdata | 1 | 141B54000 |
| 142AC5D90 | rdata | 1 | 141B54000 |
| 142AC5E50 | rdata | 1 | 141B54000 |
| 142ACE378 | rdata | 13 | 141B82FC0 |
| 142AD1EC0 | rdata | 1 | 141B970E0 |
| 142B46014 | rdata | 1 | 141E58AF0 |
| 142B46410 | rdata | 1 | 141E57B70 |
| 142B464D0 | rdata | 5 | 141E58F60 141E592B0 |
| 142B46510 | rdata | 5 | 141E594A0 |
| 142B46590 | rdata | 5 | 141E58F60 141E592B0 |
| 142B465D0 | rdata | 5 | 141E594A0 |
| 142B47AD0 | rdata | 1 | 141E5B540 |
| 142B47B10 | rdata | 1 | 141E5B540 |
| 142B48020 | rdata | 1 | 141E5B540 |
| 142B48058 | rdata | 1 | 141E5B540 |
| 142B48090 | rdata | 1 | 141E5B540 |
| 142B480D0 | rdata | 1 | 141E5B540 |
| 142B48130 | rdata | 1 | 141E5B540 |
| 142B483C3 | rdata | 1 | 141E5C340 |
| 142B48880 | rdata | 9 | 141E5D430 |
| 142B635D0 | rdata | 1 | 141E8B370 141E8B390 141E99BB0 |
| 142B64680 | rdata | 1 | 141E9DC70 |
| 142B64698 | rdata | 1 | 141E9DC70 |
| 142B65320 | rdata | 17 | 141EA2400 |
| 142B65488 | rdata | 7 | 141EA1BF0 |
| 142B654E8 | rdata | 1 | 141EA26F0 |
| 142B65520 | rdata | 1 | 141EA26F0 |
| 142B66C38 | rdata | 1 | 141EADDF0 |
| 142B66C68 | rdata | 1 | 141EADDF0 |
| 142B67F40 | rdata | 13 | 141EBBDB0 |
| 142B68140 | rdata | 13 | 141EBBDB0 |
| 142B68340 | rdata | 13 | 141EBBDB0 |
| 142B68480 | rdata | 13 | 141EBBDB0 |
| 142B685C0 | rdata | 13 | 141EBBDB0 |
| 142B68700 | rdata | 13 | 141EBBDB0 |
| 142B68840 | rdata | 13 | 141EBBDB0 |
| 142B68980 | rdata | 13 | 141EBBDB0 |
| 142B8F3C0 | rdata | 1 | 141ED0590 |
| 142B8FFF8 | rdata | 1 | 141ED2B90 |
| 142B90018 | rdata | 1 | 141ED2B90 |
| 142B9F9E3 | rdata | 1 | 141F3ECD0 |
| 142B9FA93 | rdata | 9 | 141F3E830 141F3ECD0 |
| 142B9FB63 | rdata | 1 | 141F34FC0 |
| 142B9FBAF | rdata | 17 | 141F3E1F0 141F3ECD0 |
| 142BA53B7 | rdata | 17 | 141F2FCF0 |
| 142BB373C | rdata | 9 | 141F93A40 141F93E60 |
| 142BB5740 | rdata | 1 | 141F9CF70 |
| 142BB57AC | rdata | 1 | 141F9D600 |
| 142BB70D8 | rdata | 1 | 141FA16F0 |
| 142BBB400 | rdata | 1 | 141FB9FB0 |
| 142BBB550 | rdata | 1 | 141FB8060 |
| 142BBB6F8 | rdata | 1 | 141FBA600 |
| 142BBCCD0 | rdata | 1 | 141FC9AF0 |
| 142BBF79C | rdata | 9 | 141FE0AD0 |
| 142BC062B | rdata | 9 | 141FE9830 |
| 142BCF1B0 | rdata | 31 | 14208F0C0 |
| 142BCFB10 | rdata | 1 | 142097A10 |
| 142BCFB38 | rdata | 1 | 1420978A0 |
| 142BCFB50 | rdata | 1 | 142098430 |
| 142BCFC50 | rdata | 1 | 142098430 |
| 142BCFD50 | rdata | 1 | 142098430 |
| 142BCFEE0 | rdata | 1 | 14209DBE0 |
| 142BCFF28 | rdata | 1 | 14209DBE0 |
| 142BCFF70 | rdata | 1 | 14209DBE0 |
| 142BCFF94 | rdata | 1 | 14209DBE0 |
| 142BCFFB8 | rdata | 1 | 14209E5A0 |
| 142BCFFD4 | rdata | 9 | 1420A2550 |
| 142BCFFF4 | rdata | 9 | 1420A2730 |
| 142BD0AE8 | rdata | 137 | 1420A5510 1420A5A00 1420A5B60 1420A60B0 1420A6790 1420A6E80 |
| 142BD4C34 | rdata | 9 | 1420CE840 |
| 142BD6120 | rdata | 1 | 1420C71E0 |
| 142BD62E4 | rdata | 1 | 1420CB340 |
| 142BD7490 | rdata | 1 | 1420CDF70 |
| 142BDC0E0 | rdata | 1 | 1420D84A0 |
| 142BDC140 | rdata | 1 | 1420D84A0 |
| 142BDD180 | rdata | 13 | 1420D9110 |
| 142BEE238 | rdata | 1 | 142107D00 |
| 142BEE258 | rdata | 1 | 142107310 |
| 142BF1DB0 | rdata | 1 | 142144D10 |
| 142BF75E8 | rdata | 49 | 14217A830 |
| 142C03870 | rdata | 1 | 1421BEE90 1421BFBD0 1421C0460 |
| 142C05D00 | rdata | 25 | 1421C7BC0 1421C7C80 1421C7D30 1421C7DE0 |
| 142C102D0 | rdata | 1 | 1421C82A0 |
| 142C11340 | rdata | 1 | 1421C7AA0 |
| 142C123B0 | rdata | 1 | 1421C7DE0 |
| 142C15868 | rdata | 33 | 1421DF640 1421DF700 1421DF7B0 1421DF920 1421DFCA0 |
| 142C158E8 | rdata | 33 | 1421DF640 1421DF700 1421DF7B0 1421DF920 1421DFCA0 |
| 142C15951 | rdata | 1 | 1421E2820 |
| 142C15975 | rdata | 3 | 1421E2820 |
| 142C159A0 | rdata | 5 | 1421E2E90 1421E3EC0 1421E6C90 |
| 142C159E8 | rdata | 5 | 1421E29C0 1421E2E90 1421E3EC0 1421E6C90 |
| 142C15A20 | rdata | 13 | 1421E2C70 1421E2D70 1421E6230 |
| 142C15C24 | rdata | 21 | 1421E3750 1421E3780 1421E3B40 1421E40D0 1421E6D60 1421E7050 |
| 142C15D8C | rdata | 6 | 1421E0B70 1421E3540 1421E6950 |
| 142C16BD0 | rdata | 1 | 1421FCA40 |
| 142C16BF0 | rdata | 1 | 1421FCA40 |
| 142C16C10 | rdata | 1 | 1421FD150 |
| 142C16C38 | rdata | 1 | 1421FD150 |
| 142C170B8 | rdata | 1 | 142200040 |
| 142C179E0 | rdata | 1 | 142215490 |
| 142C42F70 | rdata | 1 | 1422DA0E4 |
| 142C42FA8 | rdata | 1 | 1422DA9AC 1422DB18C |
| 142C42FD0 | rdata | 1 | 1422DA1A4 |
| 142C43010 | rdata | 17 | 1422DA1A4 |
| 142C43220 | rdata | 1 | 1422DA1A4 |
| 142C432A0 | rdata | 1 | 1422DA9AC |
| 142C432E0 | rdata | 1 | 1422DAF38 |
| 142C43320 | rdata | 1 | 1422DB630 |
| 142C43520 | rdata | 1 | 1422DB864 |
| 142C43620 | rdata | 1 | 1422DB864 |
| 142C4371C | rdata | 5 | 1422DB864 1422DB9A0 |
| 142C43818 | rdata | 1 | 1422DB864 |
| 142C43920 | rdata | 1 | 1422DC124 |
| 142C43A20 | rdata | 1 | 1422DC124 |
| 142C45140 | rdata | 1 | 1422E0038 |
| 142C4B5D0 | rdata | 1 | 1422F4000 |
| 142C4DDD0 | rdata | 1 | 1423083D8 |
| 142C4DDF0 | rdata | 1 | 1423083D8 |
| 142C4DE10 | rdata | 1 | 1423083D8 |
| 142C4DE30 | rdata | 1 | 1423083D8 |
| 142C4DE50 | rdata | 1 | 1423083D8 |
| 142C4DE70 | rdata | 1 | 1423083D8 |
| 142C4DE90 | rdata | 1 | 1423083D8 |
| 142C4DEF0 | rdata | 9 | 1423083D8 |
| 142C4DF60 | rdata | 9 | 1423083D8 |
| 142C4DFD0 | rdata | 9 | 1423083D8 |
| 142C4E040 | rdata | 9 | 1423083D8 |
| 142C4E0B0 | rdata | 9 | 1423083D8 |
| 142C4E120 | rdata | 9 | 1423083D8 |
| 142C4E190 | rdata | 9 | 1423083D8 |
| 142C4E200 | rdata | 9 | 1423083D8 |
| 142C52ED0 | rdata | 45 | 14232FC1C |
| 142C530F0 | rdata | 1 | 14232F480 |
| 142C53620 | rdata | 1 | 142331BB4 |
| 142C6B2B8 | rdata | 1 | 1423D5A10 |
| 142C6C0E0 | rdata | 13 | 1423DB090 |
| 142C6C130 | rdata | 13 | 1423DB090 |
| 142C6C170 | rdata | 13 | 1423DB090 |
| 142C6C1A0 | rdata | 13 | 1423DB090 |
