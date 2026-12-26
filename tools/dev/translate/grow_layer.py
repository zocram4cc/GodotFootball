#!/usr/bin/env python3
"""grow_layer.py: functions the PES layer lacks, with all they call, into layer_addresses.txt.

Usage: grow_layer.py --exe PES2021.exe VA...
"""
import argparse
import os
import re
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import build_layer  # noqa: E402
import driver  # noqa: E402
import data_targets  # noqa: E402
import layer_list  # noqa: E402
import xlate  # noqa: E402

PACKED = xlate.COMPUTED_RET_RANGES[0]
CODE = [(driver.CODE_LO, driver.CODE_HI), *xlate.COMPUTED_RET_RANGES]
PACKED_CONSTANT = re.compile(r"0x(1[45][0-9A-F]{7})ULL")
CHASED_MAX = 600  # packed addresses followed for one closure: some of the packer's constants are decoys, which lead on for ever


def walk(image, todo, found, held):
    """Adds to found what todo's functions reach by calls and jumps, and through the tables in data they call or jump through."""
    todo, scanned = list(todo), set(found)
    while todo:
        while todo:
            va = todo.pop()
            if va in found or va in held or va in data_targets.NEVER_TRANSLATED:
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
        todo = ["0x%X" % t for va in fresh for t in data_targets.data_targets(image, int(va, 16))]


def packed_targets(image, text):
    """The packed addresses a function loads, itself or from the image, when it ends in one of the packer's computed rets."""
    if "pes_packed_return(s" not in text:
        return set()
    img, out = xlate.Image(image), set()
    for word in PACKED_CONSTANT.findall(text):
        value = int(word, 16)
        out.add(value)
        for at in (value, value + 8):  # the second: a table of two targets, taken by a flag
            if at <= xlate.BASE + img.size - 8:
                out.add(int.from_bytes(img.read(at, 8), "little"))
    return {"0x%X" % t for t in out if PACKED[0] <= t < PACKED[1]}


def closure(image, vas, held):
    """The addresses vas need that held lacks, themselves included."""
    data = [va for va in vas if not any(lo <= int(va, 16) < hi for lo, hi in CODE)]
    if data:
        raise SystemExit("no code of the image lies at %s" % " ".join(data))
    found, loaded, chased, todo = set(), set(), 0, set(vas)
    build_layer.load_translator(image, held)
    while todo and chased < CHASED_MAX:
        before = set(found)
        walk(image, todo, found, held)
        todo = set()
        for va in found - before:
            text, why = build_layer.translate(va)
            if why:  # a decoy, or a piece the translator lacks: left out, so a match that reaches it stops there by name
                print("left out, does not translate: " + why, file=sys.stderr)
                found.discard(va)
            elif va in loaded and va not in vas and "/*UNHANDLED " in text:
                found.discard(va)  # a decoy among the packer's constants: an instruction PES's code does not have. A run that enters it names it.
            else:
                todo |= packed_targets(image, text) - found - held
                loaded |= todo
        chased += len(todo)
    if todo:
        print("%d packed addresses not followed: more than %d of them" % (len(todo), CHASED_MAX), file=sys.stderr)
    for va in vas:
        if va in data_targets.NEVER_TRANSLATED:
            print("left out, a model of the translator stands for it (stubs.json): " + va, file=sys.stderr)
        elif va not in found and va not in held:
            print("left out, there is no function at " + va, file=sys.stderr)
    return found


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--exe", required=True, help="PES2021.exe of PES 2021")
    ap.add_argument("vas", nargs="+", metavar="VA")
    args = ap.parse_args()
    made_for, listed = layer_list.read()
    layer_list.check_exe(args.exe, made_for)
    listed = {"0x" + va for va in listed}
    with tempfile.TemporaryDirectory() as d:
        laid = os.path.join(d, "PES2021.laid")
        layer_list.lay_out(args.exe, laid)
        found = closure(laid, ["0x%X" % int(va, 16) for va in args.vas], listed)
    new = layer_list.add(args.exe, {va[2:] for va in found})
    print("%s: %d functions, %d of them new to the list" % (" ".join(args.vas), len(found), new), file=sys.stderr)


if __name__ == "__main__":
    main()
