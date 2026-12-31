#!/bin/bash
# check_layer.sh LAYER [OUT_DIR]: runs every function of tools/dev/diffharness/recorded.txt in libpestranslated.a (tools/build_pes_layer.sh) and
# in the emulator on the user's own image, on the same cases, and compares what they leave, bit for bit. PES_EXE: the image. GF_DIFF_PYTHON: a
# Python with unicorn and capstone. GF_DIFF_JOBS: functions at once (2). GF_DIFF_CACHE: where the emulator's answers are kept between runs.
# GF_IMPURE_BANKS: the captures of the functions marked `bank`; without them those are named and left out. 77: something is missing.
set -u
here=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
harness=$here/../diffharness
layer=${1:?usage: check_layer.sh LAYER [OUT_DIR]} out=${2:-$(dirname "$1")/check}
[ -f "$layer" ] && [ -f "${PES_EXE:-}" ] && [ -n "${GF_DIFF_PYTHON:-}" ] || { echo "needs a built layer, PES_EXE and GF_DIFF_PYTHON"; exit 77; }
"$GF_DIFF_PYTHON" -c 'import unicorn' 2>/dev/null || { echo "needs unicorn in GF_DIFF_PYTHON"; exit 77; }
kind=$(cd "$harness" && "$GF_DIFF_PYTHON" -c 'import sys, run; print(run.image_kind(sys.argv[1]))' "$PES_EXE") || { echo "$PES_EXE cannot be read"; exit 1; }
[ "$kind" = flat ] || { echo "PES_EXE is the packed exe, which the emulator cannot run"; exit 77; }
failed=0
for set in $(grep -v '^#' "$harness/recorded.txt" | cut -d' ' -f1 | sort -u); do
  bank=()
  [ "$set" = impure ] && [ -n "${GF_IMPURE_BANKS:-}" ] && bank=(--seed-bank "$GF_IMPURE_BANKS")
  echo "== $set"
  "$GF_DIFF_PYTHON" "$here/driver.py" --check --image "$PES_EXE" --spec-dir "$harness/specs/$set" --record "$harness/recorded.txt" \
    --layer "$layer" --jobs "${GF_DIFF_JOBS:-2}" --out-dir "$out/$set" "${bank[@]}" | grep -E '^driver|diffed=False' || true
  [ "${PIPESTATUS[0]}" = 0 ] || failed=1
done
exit $failed
