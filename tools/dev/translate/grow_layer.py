#!/usr/bin/env python3
"""grow_layer.py: a function the PES layer lacks, with all it calls, into the list; for a running match also into a library it loads.

Usage: grow_layer.py --exe PES_EXE VA...                 adds them and their callees to layer_addresses.txt
       grow_layer.py --exe PES_EXE --layer DIR VA        the same, and prints the path of a library with what the calling program lacks

The second form is what pes_match_grow (CMakeLists.txt) runs when its match reaches a function it does not hold: it goes on with the library.
"""
import argparse
import concurrent.futures
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import build_layer  # noqa: E402
import driver  # noqa: E402
import gen_translated  # noqa: E402
import layer_list  # noqa: E402
import xlate  # noqa: E402

PACKED = xlate.COMPUTED_RET_RANGES[0]
CODE = [(driver.CODE_LO, driver.CODE_HI), *xlate.COMPUTED_RET_RANGES]
PACKED_CONSTANT = re.compile(r"0x(1[45][0-9A-F]{7})ULL")
CHASED_MAX = 600  # packed addresses followed for one closure: some of the packer's constants are decoys, which lead on for ever
UNIT_FUNCTIONS = 24
SYMBOL = re.compile(r" [TW] _Z16pes_fn_([0-9A-F]{9})R8PesState")


def walk(image, todo, found, held):
    """Adds to found what todo's functions reach by calls and jumps, and through the tables in data they call or jump through."""
    todo, scanned = list(todo), set(found)
    while todo:
        while todo:
            va = todo.pop()
            if va in found or va in held or va in gen_translated.NEVER_TRANSLATED:
                continue
            # Conditional tail jumps count in plain code only: the packer's bodies are full of branches never taken.
            calls = driver.direct_transfers(image, va, conditional=int(va, 16) < driver.CODE_HI)
            if not calls and not xlate.capstone_decode(image, int(va, 16)):
                if xlate.body_holding(image, int(va, 16)):  # a label: translated as its body, entered there
                    found.add(va)
                    todo.append("0x%X" % xlate.pdata_of(image).containing(int(va, 16)))
                continue
            found.add(va)
            todo += ["0x%X" % t for m, t, own in calls or () if (m == "CALL" or not own) and any(lo <= t < hi for lo, hi in CODE)]
        fresh = found - scanned
        scanned |= fresh
        todo = ["0x%X" % t for va in fresh for t in gen_translated.data_targets(image, int(va, 16))]


def packed_targets(image, text):
    """The packed addresses a function loads, itself or from the image, when it ends in one of the packer's computed rets."""
    if "pes_packed_ret(s" not in text:
        return set()
    img, out = xlate.Image(image), set()
    for word in PACKED_CONSTANT.findall(text):
        value = int(word, 16)
        out.add(value)
        if value <= xlate.BASE + img.size - 8:
            out.add(int.from_bytes(img.read(value, 8), "little"))
    return {"0x%X" % t for t in out if PACKED[0] <= t < PACKED[1]}


def closure(image, vas, held):
    """The addresses vas need that held lacks, themselves included."""
    data = [va for va in vas if not any(lo <= int(va, 16) < hi for lo, hi in CODE)]
    if data:
        raise SystemExit("no code of the image lies at %s" % " ".join(data))
    found, chased, todo = set(), 0, set(vas)
    build_layer.load_translator(image, held)
    while todo and chased < CHASED_MAX:
        before = set(found)
        walk(image, todo, found, held)
        chased += len(todo)
        todo = set()
        for va in found - before:
            text, why = build_layer.translate(va)
            if why:  # a decoy, or a piece the translator lacks: left out, so a match that reaches it stops there by name
                print("left out, does not translate: " + why, file=sys.stderr)
                found.discard(va)
            else:
                todo |= packed_targets(image, text) - found - held
    none = [va for va in vas if va not in found and va not in held]
    if none:
        raise SystemExit("there is no function at %s that translates" % " ".join(none))
    return found


def held_by(pid, layer):
    """The functions a running program holds: its own and those of the libraries it has loaded from here."""
    with open("/proc/%d/maps" % pid) as f:
        libraries = {line.split(None, 5)[5].strip() for line in f if os.path.join(layer, "grow") + "/" in line}
    names = subprocess.run(["nm", "-D", "--defined-only", "/proc/%d/exe" % pid, *sorted(libraries)], capture_output=True, text=True, check=True)
    return {"0x" + va for va in SYMBOL.findall(names.stdout)}


def library(image, layer, found, held, jobs):
    """The path of a shared library with found, whose calls to held go to the program that loads it."""
    build_layer.load_translator(image, frozenset(held | found))
    texts = [build_layer.translate(va)[0] for va in sorted(found)]
    outside = build_layer.outside_calls(image, "".join(texts))
    if outside:
        raise SystemExit("the new functions call %s, which the closure left out" % " ".join(outside))
    name = os.path.join(layer, "grow", build_layer.digest(*texts, *build_layer.contents(build_layer.headers())))
    if os.path.exists(name + ".so"):
        return name + ".so"
    os.makedirs(os.path.dirname(name), exist_ok=True)
    units = [name + ".%d.cc" % k for k in range(0, len(texts), UNIT_FUNCTIONS)]
    for k, unit in enumerate(units):
        build_layer.put(unit, "".join(texts[k * UNIT_FUNCTIONS:(k + 1) * UNIT_FUNCTIONS]))
    compiler = [a if a != "-fPIE" else "-fPIC" for a in build_layer.COMPILE]
    with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
        list(pool.map(lambda u: subprocess.run(compiler + ["-o", u + ".o", u], check=True), units))
    subprocess.run([compiler[0], "-shared", *("-Wl,--wrap=" + s for s in build_layer.wraps()), "-o", name + ".new", *(u + ".o" for u in units)], check=True)
    os.replace(name + ".new", name + ".so")
    for u in units:
        os.remove(u + ".o")
        os.remove(u)
    return name + ".so"


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--exe", required=True, help="the dump of the running game (tools/pes21_import/README.md)")
    ap.add_argument("--layer", metavar="DIR", help="build_pes_layer.sh's --out; the calling process is the program that lacks VA")
    ap.add_argument("--jobs", type=int, default=5)
    ap.add_argument("vas", nargs="+", metavar="VA")
    args = ap.parse_args()
    made_for, listed = layer_list.read()
    layer_list.check_image(args.exe, made_for)
    listed = {"0x" + va for va in listed}
    layer = os.path.realpath(args.layer) if args.layer else None
    held = held_by(os.getppid(), layer) if layer else listed
    found = closure(args.exe, ["0x%X" % int(va, 16) for va in args.vas], held)
    new = layer_list.add(args.exe, {va[2:] for va in found})
    print("%s: %d functions, %d of them new to the list" % (" ".join(args.vas), len(found), new), file=sys.stderr)
    if layer:
        print(library(args.exe, layer, found, held, args.jobs))


if __name__ == "__main__":
    main()
