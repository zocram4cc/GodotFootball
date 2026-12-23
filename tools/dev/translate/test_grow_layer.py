#!/usr/bin/env python3
"""test_grow_layer.py: grow_layer.py finds what a new address needs, from the user's image (PES_EXE; exit 77 without it).

The committed list is closed: a function taken out of it together with everything it calls comes back whole from that one address, a label
inside a body with the body, and what the list still holds is not named again. An address that is no code is refused by name, and
a call to a function outside the list is found.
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
    caller, called = "0x15B695901", "0x15AE36205"
    text = "/*OUT-OF-SET CALL 0x%s*/ /*OUT-OF-SET CALL 0x15AE36205*/ /*OUT-OF-SET CALL 0x14B7C9B95*/" % "1AF4C36C4"
    check("a call out of the list is found where it is a function: not one of data, or past the code",
          grow_layer.build_layer.outside_calls(exe, text) == [called])
    check("and comes with its caller", called in grow_layer.closure(exe, [caller], held - {caller, called}))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
