#!/usr/bin/env python3
"""prove_bounded.py: replay captured or synthetic calls of ROOT on a capture-bounded closure and record the proof.

Each snapshot (a REAL capture dir, unpacked, or a SYNTHETIC state dir from synth.py) is traced (frame_trace.py recorded, with the
root's spec in SPEC_DIR) and replayed (snapdiff.py --bounded --only ROOT): PES's bytes against the translated closure, the return
value and every written byte. With --merge a proven run is written to results_trapaction.json (record: bounded, the real and
synthetic counts, own-block coverage) and the functions the replays entered go to closure_<tag>.json, which gen_translated.py
reads so the layer holds exactly what the proof ran.

Usage (harness Python): PES_EXE=<pes_full.bin> RV_HOOKS=<hooks cfg of the captures> prove_bounded.py ROOT WORK --tag TAG
         [--real CAPDIR ...] [--synth STATEDIR ...] [--note TEXT] [--merge]
  The root's spec must exist (closure.py --members-file with the root only). A snapshot that the PES run cannot replay (a page the
  capture lacks) is excluded by snapdiff and makes the run unproven: pass only states that replay. WORK is scratch.
"""
import argparse
import json
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
SPEC_ROOT = os.path.join(REPO, "tools", "dev", "diffharness", "specs")
RESULTS = os.path.join(HERE, "results_trapaction.json")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("root")
    ap.add_argument("work")
    ap.add_argument("--tag", required=True, help="names closure_<tag>.json")
    ap.add_argument("--real", action="append", default=[], help="a REAL capture of a call of the root (unpacked)")
    ap.add_argument("--synth", action="append", default=[], help="a SYNTHETIC state of the root (synth.py output)")
    ap.add_argument("--note", default="", help="added to the record's note")
    ap.add_argument("--merge", action="store_true")
    ap.add_argument("--native", action="store_true", help="snapdiff --native: also run each call on GF's native heap (links pes_native.cpp, which defines the gf-service stubs)")
    ap.add_argument("--spec-set", default="trapaction", help="spec subdirectory of specs/ holding the root's spec (trapaction, proccam, ...)")
    ap.add_argument("--results", default=RESULTS, help="the results file --merge writes (translate/results_<set>.json; gen reads each)")
    a = ap.parse_args()
    root = a.root.upper().replace("0X", "0x")
    image, hooks = os.environ["PES_EXE"], os.environ["RV_HOOKS"]
    spec_dir = os.path.join(SPEC_ROOT, a.spec_set)
    os.makedirs(a.work, exist_ok=True)
    snaps = []
    for d in a.real + a.synth:
        trace = os.path.join(a.work, "tr_" + os.path.basename(d.rstrip("/")))
        subprocess.check_call([sys.executable, os.path.join(HERE, "frame_trace.py"), "recorded", d, "--hooks", hooks, "--out", trace,
                               "--spec-dir", spec_dir, "--image", image], stdout=subprocess.DEVNULL)
        snaps += ["--snapshot", "%s=%s" % (d, trace)]
    res = os.path.join(a.work, "res.json")
    out_dir = os.path.join(a.work, "build")
    native = ["--native"] if a.native else []
    subprocess.call([sys.executable, os.path.join(HERE, "snapdiff.py"), "--image", image, "--out-dir", out_dir, "--spec-dir", spec_dir,
                     *snaps, "--only", root, "--hooks", hooks, "--bounded", "--results", res, *native])
    raw = next((r for r in json.load(open(res))["results"] if r["va"].upper() == root.upper()), None)
    print("%s: proven=%s calls=%s replayed=%s excluded=%s mismatches=%s own_block=%s" % (
        root, raw and raw["proven"], raw and raw["calls"], raw and raw["replayed"], raw and raw["excluded"],
        raw and len(raw["mismatches"]), raw and raw["own_block"]))
    if not (a.merge and raw is not None and raw["proven"]):
        return
    own = raw["own_block"]
    note = ("proof snapdiff --bounded: every replayed call bit-exact, %d of %d: %d REAL captured call(s)%s; the closure is "
            "capture-bounded (the functions the replays entered), every other call aborts loudly. %s"
            % (raw["replayed"], raw["calls"], len(a.real),
               (" and %d SYNTHETIC state(s) (synth.py: values chosen over a real capture's memory)" % len(a.synth)) if a.synth else "",
               a.note)).strip()
    rec = {"aborted": 0, "bounded": True, "capped": 0, "cases": 0, "closure_file": "closure_%s.json" % a.tag, "coverage": {root: own},
           "dead_blocks": {}, "diffed": True, "failed": 0, "failure_class": None, "icount_max": 0, "nonreturn": 0, "note": note,
           "proof": "snapdiff", "requested": 0,
           "snapdiff": {"calls": raw["calls"], "mismatches": len(raw["mismatches"]), "own_block": own, "replayed": raw["replayed"],
                        "source": "tools/dev/translate/results_trapaction.json"},
           "stubs": [], "translated": True, "va": root}
    if a.synth:
        rec["synthetic"] = True
        rec["synthetic_cases"] = len(a.synth)
    # Native services are served by pes_native.cpp in the layer (gen_dispatch refuses a VA that is both); under --native the
    # replay ran them natively too (snapdiff drops them from the translated set and compares that run), so the proof covers
    # the layer as dispatched and they are not closure members.
    sys.path.insert(0, HERE)
    import gen_dispatch
    natives = {v.upper() for v in gen_dispatch.natives()}
    members = sorted(m for m in json.load(open(os.path.join(out_dir, "gen", root[2:], "members.json")))
                     if m.upper() != root.upper() and m.upper() not in natives)
    with open(os.path.join(HERE, "closure_%s.json" % a.tag), "w") as f:
        json.dump({"note": "the functions the capture-bounded proof of %s entered (prove_bounded.py). VAs only." % root, "root": root,
                   "members": members}, f, indent=1)
        f.write("\n")
    doc = json.load(open(a.results))
    doc["results"] = [r for r in doc["results"] if r["va"].upper() != root.upper()] + [rec]
    with open(a.results, "w") as f:
        json.dump(doc, f, indent=1)
        f.write("\n")


if __name__ == "__main__":
    main()
