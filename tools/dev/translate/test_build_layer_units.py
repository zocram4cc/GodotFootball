#!/usr/bin/env python3
"""test_build_layer_units.py: how build_layer.py divides the functions into units to compile.

A function pes_match puts its own in front of (`--wrap` in CMakeLists.txt) is a unit of its own: the linker redirects only calls from
other objects, so a caller compiled with it calls PES's function past pes_match's (a goal's scene then never loaded its files).
A new address changes the unit it falls in and no other. Exit 0 green, 1 red.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import build_layer  # noqa: E402
import layer_list  # noqa: E402


def main():
    failed = []

    def check(name, ok):
        print(("ok   " if ok else "FAIL ") + name)
        if not ok:
            failed.append(name)

    _, addresses = layer_list.read()
    wrapped = build_layer.wrapped_functions()
    units = list(build_layer.groups(addresses, wrapped))
    check("CMakeLists.txt names wrapped functions, 1414A8790 (a file is opened) among them", "1414A8790" in wrapped)
    check("each wrapped function is a unit of its own", all([va] in units for va in wrapped))
    check("the units hold every address once, in order", [va for unit in units for va in unit] == addresses)
    middle = addresses[len(addresses) // 2]
    without = list(build_layer.groups([va for va in addresses if va != middle], wrapped))
    check("one address more changes two units at most", len({tuple(u) for u in units} - {tuple(u) for u in without}) <= 2)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
