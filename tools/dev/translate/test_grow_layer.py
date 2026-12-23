#!/usr/bin/env python3
"""test_grow_layer.py: grow_layer.py finds what a new address needs, from the user's image (PES_EXE; exit 77 without it).

The committed list is closed: a function taken out of it together with everything it calls comes back whole from that one address, a label
inside a body with the body, and what the list still holds is not named again. An address that is no code, or that does not translate, is
refused by name.
Exit 0 green, 1 red.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)


def main():
    exe = os.environ.get("PES_EXE")
    if not exe:
        print("SKIP: PES_EXE is not set")
        return 77
    import driver
    import grow_layer
    import layer_list
    held = {"0x" + va for va in layer_list.read()[1]}
    failed = []

    def check(name, ok):
        print(("ok   " if ok else "FAIL ") + name)
        if not ok:
            failed.append(name)

    def callees(va):
        return {"0x%X" % t for m, t, own in driver.direct_transfers(exe, va) if m == "CALL" or not own} & held

    root = "0x1406F6CE0"
    first = callees(root)
    second = set().union(*map(callees, first)) - {root}
    gone = {root} | first | second
    check("a function's callees and theirs come back (%d)" % len(gone), len(gone) > 5 and grow_layer.closure(exe, [root], held - gone) == gone)
    check("what is held is not named again", grow_layer.closure(exe, [root], held - {root}) == {root})
    label, body = "0x1400BD605", "0x1400BD5C0"
    check("a label comes with its body", {label, body} <= grow_layer.closure(exe, [label], held - {label, body}))
    try:
        grow_layer.closure(exe, ["0x142600000"], held)
        check("an address of data is refused", False)
    except SystemExit as e:
        check("an address of data is refused: %s" % e, "142600000" in str(e))
    try:
        grow_layer.closure(exe, ["0x15A00E447"], held)  # `mov ss`: the translator lacks it
        check("code that does not translate is refused", False)
    except SystemExit as e:
        check("code that does not translate is refused: %s" % e, "15A00E447" in str(e))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
