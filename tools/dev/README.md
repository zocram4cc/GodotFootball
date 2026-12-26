# tools/dev

Scripts for people who work on the project. The match itself is explained in [architecture](../../docs/architecture.md).

On this page:

- **Is the translation right?** Four checks that compare the translated C++ with PES's own code.
- **Many matches unattended** (`soak.py`): finds where a match stops.
- **Survey mode**: lists what the translated code reaches without a translation.
- **Synthetic states** and **diff caches**: how test inputs are made up and how results are kept.

The folders beside this page: [rendezvous](rendezvous/README.md) (capturing a running PES), [diffharness](diffharness/README.md) (single functions in an
emulator), [match_cases](match_cases/README.md) (making a match reach a rare case), [match_frames](match_frames/README.md) (small readers of a match's
frames) and [dt18](dt18/README.md) (how the [atlas of tuning values](../../docs/atlas/README.md) is made).

## Diff caches

Each `driver.py` run keeps two caches under its cache root (`GF_DIFF_CACHE`, which worktrees can share; else `<out dir>/cache/`), never in `gen/`, which every run
regenerates). A hit gives exactly what the uncached step gives; whatever cannot be shown unchanged runs as before
(`translate/buildcache.py` has the keys and the validity rules).

- **Objects** (`obj/<sha256>.o` under the cache root): one object per translation unit, keyed by the compiler, the flags, the TU's bytes and the bytes of every build-tree header it includes (transitively). A build compiles its TUs in parallel (`--cc-jobs`, default 4, across the whole run) and links them. A TU is shared across VAs with identical content. A hit touches its object; each run trims the directory to `OBJECT_CAP_BYTES` (4 GiB), least recently used first.
- **Records** (`records/<key>/<digest>/`): `run.py`'s outputs for one VA (corpus, trace, addresses, aborts), keyed by the image, the spec, this VA's seed and bank files, `run.py`, the harness interpreter and the flags. Every file `run.py` opens is digested at the open, and a file that changed while the run was in flight leaves no record. A hit also needs every file the run read (its data files, the modules it loaded, the libraries it mapped) to hash as recorded, and every decode it took from `xlate` (`capstone_decode`, `CCMAP`) to recompute as recorded. `stubs.json` counts only through the models `run.py` installs (VA and `do`) and the specs' `stub_refs`, so an edit to any other entry keeps every record. A translator-only change (`xlate.py`, `flow.py`, `pdata.py`, the layer) hits; a change to anything `run.py` reads misses, and a change to `buildcache.py` misses everything (it is the recorder). Failed runs are never kept. Records are trimmed to `CORPUS_CAP_BYTES` (10 GiB), least recently used first.
- A layer header edit misses the objects of the TUs that include it and hits the corpus. To reset, delete
  the cache root. The driver ends with `driver: cache corpus hit=N miss=M object compiled=N hit=N`.

## Synthetic states: `translate/synth.py`

`synth.py SRC OUT --spec SPEC.json [--hooks CFG]` writes SYNTHETIC states of one full rendezvous capture (unpack it first with
`rendezvous/capz.py unpack`; an archived slim capture is restored only with `rendezvous/slim.py --restore`) in the layout
`frame_trace.py recorded` and `snapdiff.py --bounded` replay: one directory per case,
each with `index.json` (its `synthetic` key says SYNTHETIC and records every chosen value and address), `call.bin` and `mem.bin`.
The same spec and seed write the same bytes. The spec is documented in the module docstring. In short:

- `fields`: `at` is a register (`rcx`, `edx`, `xmm3`), `reg:NAME+off+...`, `mem:VA+off+...` or `va:VA`; every offset but the last
  dereferences. `type` is a scalar or `hex`; `values` or `range` draws the value; `plus` adds the drawn value to a word read first.
- `cases` (explicit values per field) or `count` (draws); `seed` is required.
- `entry`, `stop`, `reach` and `start` make the spec emulated: PES's bytes run from the capture (the harness Python with unicorn,
  `--hooks` required). The values are written at the first arrival at `entry`, the state is captured at `stop`, and `reach` keeps
  only the cases whose run enters that VA afterwards. `start: return` runs the capture's call to its return first.
- `as` writes a static state as a call of another function (rv.entry_va) over the capture's memory, with no run.

## Is the translation right: four checks

| check | what it proves | cost |
|---|---|---|
| `translate/insn_check.py --image PES_EXE --out-dir DIR` (ctest `translate_insn_check`) | every instruction form of the layer's functions, as `xlate.py` translates it, gives the registers, flags and memory the CPU gives | 20 s, no capture |
| `translate/native_replay.py check CAPTURE --lib libpestranslated.a [--job]` | every function one captured call reaches, run as PES's bytes and as the translated C++ from the same state, on the paths that call took | 20 s for 764 functions |
| `translate/check_layer.sh LAYER` (ctest `pes_layer_answers_like_pes`, label `layer`) | the 4,020 functions of `diffharness/recorded.txt` in the built layer, against PES's bytes in the emulator | 10 min with kept answers |
| `translate/snapdiff.py`, `driver.py` | one function per capture, in the emulator, with import models | 0.4 s a call |

- `insn_check` comes first for a change to `xlate.py`: a wrong instruction there is wrong in every function, and neither the emulator
  (it has the same mistake for RCPPS and RSQRTPS) nor a random corpus (it reaches half of a function's blocks) finds it reliably.
- `native_replay` maps the capture at its own addresses and lets the captured thread carry on, on the CPU. `--job` runs to the end of
  the frame job the capture lies in, not only to the captured call's return. A run that reaches a system call stops there (`STOP`);
  what ran before it counts. `rax` and `xmm0` are compared but counted apart: a function that returns nothing leaves anything there.
- Both sides call the layer's own float functions: the captures ran Wine's, whose last bits differ (`pes_stubs.hpp`). Expected
  differences: the lock wrappers, the clock and the thread id, and whatever reaches a GF service (`stubs.json`: the graphics allocator).
- Before each check the runner changes 2,600 pages in a child and refuses to go on unless its own comparison sees every one. To doubt a
  result, run PES against itself (both children native): it must be all identical.
- A function "entered but not in the layer" is work left, not a failure: `grow_layer.py --exe PES2021.exe ADDRESS` adds it.

## Many matches unattended: `soak.py`

`soak.py --program build/apps/pes_match --state DIR --out DIR --until HH:MM` plays full matches of two random teams of the install, two at once, without
Godot, until that time, and goes on with the next one when it is called again. `--report` adds the results up; `--again N` plays run N once more, the same
match with the same orders. `DIR` of `--state` is a state without a match. A run ends well when PES waits after the final whistle, or the shoot-out,
and takes the match down at the order `leave`; `pes_match --one-match` then ends with 0. Anything else is a stop: the function the layer lacks, the frame and the
signal, or a hang (no frame for 240 s, or 20,000 frames in which neither clock nor score moves). Its orders and its stderr stay in `--out`.

A run chooses the teams, PES's seed and the coach's orders; with `--settings` also the match's length, extra time, shoot-out, night, weather and kits, and with
`--stadiums` the stadium. `--set NAME=N` fixes one for all runs. Which fields of PES's these are, and which are not known yet: `docs/ports/pes-port-AnyTeams.md` 5.
Use another `--out` for another choice: run N of a seed is one match.
`--teams N ...` draws from these teams only: an edit save may give one placeholder squad to many (141 of the 210 in a 4cc save of 2026: 23 centre backs of 77, no
keeper), and what such matches show of fouls and goals says nothing about the others. `--report` names runs that are the same match ("alike"): the ball at the same
places as three minutes of the first half in a row begin.

## Untranslated callees: survey mode (`GF_PES_SURVEY=<file>`)

Lists what translated code reaches without a translation.

- Off by default. An untranslated target aborts (`PES_DISPATCH_UNTRANSLATED`) after its recovery, if any.
- Set: every hit is counted and the run goes on. The recovery (`pes_dispatch_missing_handler`) runs first when one is installed; it may not return. A call with no recovery has no effect.
- A survey run exits **79** (`kPesSurveyExitCode`), with or without hits.
- The list is rewritten at each new target and at exit, one line per target: `target hits first_frame caller_offset`.
  `first_frame` is the logic frame of the first hit. `caller_offset` is the return address into the calling function minus
  the executable's load bias: `nm -C -n build/apps/pes_match` names the function that holds it (a translated `pes_fn_<VA>`
  or GF code).
- Memory no region holds is listed too: a read of it returns zero and a write is dropped, so it is a piece of PES state GF has not
  built. One line per code site and 4 KiB page: `miss read|write address width hits first_frame caller_offset`.
- A skipped call changes what runs after it, so later hits are a lower bound for that run. Survey several seeds.
- Header `src/pes/translated/pes_survey.hpp`; the hook is in the generated `pes_dispatch_gen.cpp`. Test:
  `translate_pes_survey_test`.
