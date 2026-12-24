# DiffHarness: the differential test harness

PES's own functions run in an emulator over the user's unpacked executable
image; the translated functions run on the same inputs; outputs must match bit for bit.

Layout:

- `run.py` — the emulator core (unicorn). Maps the image flat
  (file offset = VA − 0x140000000), a stack, synthetic heap regions; sets
  argument registers per the Windows x64 ABI; stubs callees by VA; hooks
  unmapped reads so an unmodelled global stops the run with a clear message
  instead of a crash; stops at the function's return.
- `specs/<fn>.json` — per-function memory-layout spec: which regions at which
  base addresses, which offsets each named input lands at, which callees are
  stubbed and with what behaviour, which registers carry arguments and return
  values. `run.py --check-spec` validates a spec against the image (entry and
  stub VAs mapped, regions disjoint) before running.
- No PES bytes live here: specs cite VAs; constants and edge vectors are read
  from the user's image at generation time (boundary builders, `from_image`
  post-fills, full-range enumerations — never committed tables).

Images: `PES_EXE` must be an UNPACKED image. A packed `PES2021.exe` is
refused structurally (its filesize equals the section table's max raw end;
the dump appends live pages past it): packed bytes differ from the image's
at every code VA, so emulating them computes garbage. The C++ compare
binaries load their constants from the packed exe (`$PES21_ROOT/PES2021.exe`,
whose section table addresses .rdata/.text correctly); only the corpus
generator needs the unpacked image.

Usage (normally `tools/dev/translate/check_layer.sh LAYER`, ctest `pes_layer_answers_like_pes`, which runs every function of
`recorded.txt` in the built layer and here, and compares; the form below makes one function's reference cases):

    export GF_DIFF_PYTHON=python-with-unicorn-and-capstone
    export PES_EXE=/path/to/unpacked/image
    $GF_DIFF_PYTHON tools/dev/diffharness/run.py --exe $PES_EXE \
        --spec tools/dev/diffharness/specs/pilot/140439EF0.json --out build/one.jsonl

## Real-instance cases (seed banks)

A bank holds one seed per live instance of an argument class. Case n then runs on instance n % N, with that instance's
real bytes in its regions.

    python3 tools/dev/translate/seed.py --live LIVE --spec-dir specs/impure --out BANKS --bank-classes CLASSES.json
    python3 tools/dev/diffharness/run.py --exe "$PES_EXE" --spec specs/impure/1404F8C70.json --out corp.jsonl \
        --seed-bank BANKS [--perturb]

- `CLASSES.json` maps a lower-case spec name to the class of its A0 root: `team` (T[0], T[1]), `man`, `anime`, `slot`
  (the 22 on-pitch records), or `none` (G only). The classes are INF: the argmap where it names one, otherwise A0
  chains through the team child slots +0x6D48/+0x6D50.
- An input that names a field an instance holds takes that instance's real value. With `--perturb`, each (case, field)
  is deterministically one of: real, nearby (±1 or ±2 for integers, ±5% for f32), the same field of instance n+1, or
  the spec's own draw. A field no instance holds keeps its draw.
- Regions are zeroed before each banked case, so one instance's bytes never leak into the next.
- A failing case (an access through a value no region covers) is logged on stderr as `case N failed: unmodelled read at
  0x...` and skipped. The corpus holds the passing cases, and each record carries `inst`.
- The translated side reads `inst` per record: `translate/driver.py --seed-bank BANKS [--perturb]`.
