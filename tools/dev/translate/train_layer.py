#!/usr/bin/env python3
"""train_layer.py: makes layer_profile.txt.xz, the counts of one match that build_layer.py --profile builds a faster layer from.

Usage: python3 tools/dev/translate/train_layer.py --exe PES_EXE --pes PES_FOLDER --state STATE_DIR --work DIR [--jobs N]

Builds the layer with counters and pes_match on it under DIR, plays one match, and writes the profile beside this script. The profile
holds, for every translated function that ran: its name (its address), a checksum of its code's shape, how often each path ran and
which functions its calls through a table went to. No code, data or text of PES, and no path of this PC. Takes about half an hour.
"""
import argparse
import glob
import lzma
import os
import re
import shutil
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
PROFILE = os.path.join(HERE, "layer_profile.txt.xz")
MATCH = ["--home", "705", "--away", "712", "--seed", "11", "--one-match"]  # not a match anything is checked on
# pes_match ends with _Exit, which skips the writing of the counts.
FLUSH = "void __real__Exit(int);\nint __llvm_profile_write_file(void);\nvoid __wrap__Exit(int c) { __llvm_profile_write_file(); __real__Exit(c); }\n"
KEPT = ("__llvm_profile_runtime", "__llvm_profile_write_file", "__llvm_profile_instrument_target", "__llvm_profile_instrument_memop")
RECORD = re.compile(r"_Z16pes_fn_[0-9A-F]{9}R8PesState\n")


def translated_only(text):
    """llvm-profdata's text with the records of the translated functions alone: the others are named with this PC's paths."""
    head = re.match(r"(?:# IR level.*\n|:.*\n)*", text)[0]
    records = re.split(r"\n\n+", text[len(head):].strip("\n"))
    return head + "".join(r[r.index("_Z16"):] + "\n\n" for r in records if "_Z16" in r and RECORD.match(r[r.index("_Z16"):]))


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    for name in ("--exe", "--pes", "--state", "--work"):
        ap.add_argument(name, required=True)
    ap.add_argument("--jobs", type=int, default=os.cpu_count())
    args = ap.parse_args()
    exe, work = os.path.abspath(args.exe), os.path.abspath(args.work)
    layer, build, counts = (os.path.join(work, n) for n in ("layer", "build", "counts"))
    shutil.rmtree(counts, ignore_errors=True)
    os.makedirs(counts)

    def run(*command, **more):
        subprocess.run(command, check=True, **more)

    flush = os.path.join(work, "flush.o")
    run("clang", "-O2", "-fPIE", "-x", "c", "-c", "-o", flush, "-", input=FLUSH.encode())
    run(os.path.join(REPO, "tools", "build_pes_layer.sh"), "--exe", exe, "--out", layer, "--jobs", str(args.jobs), "--cxxflags=-fprofile-generate")
    runtime = subprocess.run(["clang++", "-print-file-name=libclang_rt.profile.a"], capture_output=True, text=True, check=True).stdout.strip()
    if not os.path.isabs(runtime):
        runtime = glob.glob(os.path.join(subprocess.run(["clang++", "-print-resource-dir"], capture_output=True, text=True, check=True).stdout.strip(),
                                         "lib", "*", "libclang_rt.profile*.a"))[0]
    run("cmake", "-S", REPO, "-B", build, "-DPES_EXE=" + exe, "-DGF_PES_FRAME_LAYER=" + os.path.join(layer, "libpestranslated.a"),
        "-DCMAKE_EXE_LINKER_FLAGS=-Wl,--wrap=_Exit " + " ".join("-Wl,-u," + s for s in KEPT),
        "-DCMAKE_CXX_STANDARD_LIBRARIES=%s %s" % (flush, runtime))
    run("cmake", "--build", build, "-j%d" % args.jobs, "--target", "pes_match")
    run(os.path.join(build, "apps", "pes_match"), os.path.abspath(args.state), exe, os.path.abspath(args.pes), *MATCH,
        env=dict(os.environ, LLVM_PROFILE_FILE=os.path.join(counts, "%p.profraw")), stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL)
    text = os.path.join(work, "profile.txt")
    run("llvm-profdata", "merge", "--sparse", "--text", "-o", text, *glob.glob(os.path.join(counts, "*.profraw")))
    with open(text) as f:
        kept = translated_only(f.read())
    with lzma.open(PROFILE + ".new", "wt", preset=9) as f:
        f.write(kept)
    os.replace(PROFILE + ".new", PROFILE)
    print("%s: %d bytes" % (PROFILE, os.path.getsize(PROFILE)))


if __name__ == "__main__":
    main()
