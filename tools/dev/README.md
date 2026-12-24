# tools/dev

Developer scripts.

## Diff caches

Each `driver.py` run keeps two caches under its cache root (`GF_DIFF_CACHE`, which worktrees can share; else `<out dir>/cache/`), never in `gen/`, which every run
regenerates). A hit gives exactly what the uncached step gives; whatever cannot be shown unchanged runs as before
(`translate/buildcache.py` has the keys and the validity rules).

- **Objects** (`obj/<sha256>.o` under the cache root): one object per translation unit, keyed by the compiler, the flags, the TU's bytes and the bytes of every build-tree header it includes (transitively). A build compiles its TUs in parallel (`--cc-jobs`, default 4, across the whole run) and links them. A TU is shared across VAs with identical content. A hit touches its object; each run trims the directory to `OBJECT_CAP_BYTES` (4 GiB), least recently used first.
- **Records** (`records/<key>/<digest>/`): `run.py`'s outputs for one VA (corpus, trace, addresses, aborts), keyed by the image, the spec, this VA's seed and bank files, `run.py`, the harness interpreter and the flags. Every file `run.py` opens is digested at the open, and a file that changed while the run was in flight leaves no record. A hit also needs every file the run read (its data files, the modules it loaded, the libraries it mapped) to hash as recorded, and every decode it took from `xlate` (`capstone_decode`, `CCMAP`) to recompute as recorded. `stubs.json` counts only through the models `run.py` installs (VA and `do`) and the specs' `stub_refs`, so an edit to any other entry keeps every record. A translator-only change (`xlate.py`, `flow.py`, `pdata.py`, `gen_translated.py`, the layer) hits; a change to anything `run.py` reads misses, and a change to `buildcache.py` misses everything (it is the recorder). Failed runs are never kept. Records are trimmed to `CORPUS_CAP_BYTES` (10 GiB), least recently used first.
- A layer header edit misses the objects of the TUs that include it and hits the corpus. To reset, delete
  `<build>/<set>-check/cache`. The driver ends with `driver: cache corpus hit=N miss=M object compiled=N hit=N`.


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

Retired scripts and their spec form:

- `synth_call.py STATE OUT --entry VA --reg R=V --poke A=HEX`: `as` = VA, one `fields` entry per register (`type` `u32` for
  `edx`, `r8d`) and one `hex` field per poke (`synth_members.py` builds these).
- `synth_walk.py SRC OUT --entry VA [--hook-name N] [--patch-clear]`: `start: return`, `entry` = `stop` = VA, `hook` = N;
  `--patch-clear` is the field `reg:rcx+0x3EC0` (u32, value 5). `--in-call` is the same spec with the default `start: call`.
- `hdrsyn.py`, `chsyn.py`, `rootsyn2.py` (KickMotion scratch): emulated specs with `entry` = the builder, chooser or reader and
  `reach` = the branch VA the draws must open, or `stop` = `entry` with the arguments as fields.
- `synth_trapkind.py` and `synth_trajleaf.py` (RestingBall) write their states with `synth.py` (one-case specs of `as` + one `hex`
  field per poke; `stop` for the walk to a callee). `synth_specs/` holds committed specs (`trap_dribble_start.json`). Not folded in
  yet: `synth_press_order.py` (PressAI) and `synth_chooser.py` (KickMotion) keep their own case generators until those branches
  land. Their list-entry writes need a repeat field.

## Is the translation right: three checks, cheapest first

| check | what it proves | cost |
|---|---|---|
| `translate/insn_check.py --image PES_EXE --out-dir DIR` (ctest `translate_insn_check`) | every instruction form of the in-scope code, as `xlate.py` translates it, gives the registers, flags and memory the CPU gives | 20 s, no capture |
| `translate/native_replay.py check CAPTURE --lib libpestranslated.a [--job]` | every function one captured call reaches, run as PES's bytes and as the translated C++ from the same state, on the paths that call took | 20 s for 764 functions |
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
- A function "entered but not in the layer" is work left, not a failure. `gen_translated.py --image PES_EXE --whole DIR` translates
  everything in scope and all it reaches into DIR in one pass (about 220 s of CPU, nothing committed) and reports what is left open; a
  library built from DIR gives `native_replay` a layer without holes. Its `OBSERVED` takes what a run still names.

## Untranslated callees: survey, lister, hooks

Three tools find what translated code reaches without a translation, before a cutover. Rule: **survey first, then translate
the whole list in one batch** (one `gen_translated.py` regeneration, one gate). Never translate one callee per smoke.

### 1. Survey mode (`GF_PES_SURVEY=<file>`, runtime)

- Off by default. An untranslated target aborts (`PES_DISPATCH_UNTRANSLATED`) after its recovery, if any, as before.
- Set: every hit is counted and the run goes on. The recovery (`pes_dispatch_missing_handler`, GF's pre-cutover path for
  that call) runs first when one is installed; it may not return. A call with no recovery has no effect.
- A survey run never passes as a smoke: it exits **79** (`kPesSurveyExitCode`), with or without hits.
- The list is rewritten at each new target and at exit, one line per target: `target hits first_frame caller_offset`.
  `first_frame` is the logic frame of the first hit. `caller_offset` is the return address into the calling function minus
  the executable's load bias: `nm -C -n build/apps/gfsim_run` names the function that holds it (a translated `pes_fn_<VA>`
  or GF code).
- Memory no region holds is listed too: a read of it returns zero and a write is dropped, so it is a piece of PES state GF has not
  built. One line per code site and 4 KiB page: `miss read|write address width hits first_frame caller_offset`.
- A skipped call changes what runs after it, so later hits are a lower bound for that run. Survey several seeds.
- Header `src/pes/translated/pes_survey.hpp`; the hook is in the generated `pes_dispatch_gen.cpp`. Test:
  `translate_pes_survey_test`.

### 2. Static lister (`translate/untranslated_callees.py`)

    tools/dev/translate/untranslated_callees.py [--layer DIR] VA...

- Walks the calls from each root through the layer (`pes_fn_<VA>(s)` calls) and lists every `OUT-OF-SET CALL` marker it
  reaches, with its call sites as `callerVA:line` in the layer file.
- Default layer: `src/pes/translated`. For a branch's layer, extract it (`git archive <branch> src/pes/translated`) and pass
  `--layer`. Exit 2 when a root is not translated in that layer.
- A marker whose callee is also in the layer still aborts at its call site: the caller's build did not link the callee. The
  lister says so.
- Test: `translate_untranslated_callees_test`.

### 3. Hook generator (`--hooks`)

    PES_EXE=<flat image> tools/dev/translate/untranslated_callees.py --hooks [--first N] [--every N] [--prefix NAME] VA...

- Prints `hook_plan.py` TARGETS rows (`("callee_<VA>", 0x<VA>, "note"),`) and `hooks.cfg` lines
  (`hook NAME VA LEN FIRST EVERY BYTES`). Defaults: FIRST 1, EVERY 20, the rule for a new hook.
- The prologue check is hook_plan's: the target must be a `.pdata` function entry, and `rv_hooks.displaced_window` must
  cover 14 bytes with whole, branch-free, rip-free instructions. A refusal prints `# REFUSE 0x<VA>: reason`; the exit status
  is 1 when any target is refused.
- Main arms the hooks: paste the rows into TARGETS and the lines into `hooks.cfg`. Agents never edit `hooks.cfg`.
