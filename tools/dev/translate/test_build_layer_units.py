#!/usr/bin/env python3
"""test_build_layer_units.py: how build_layer.py divides the functions into units to compile.

A function pes_match puts its own in front of (`--wrap` in CMakeLists.txt) is a unit of its own: the linker redirects only calls from
other objects, so a caller compiled with it calls PES's function past pes_match's (a goal's scene then never loaded its files).
A new address changes the unit it falls in and no other. A program's own definition of any function takes the place of PES's, for callers of
the same unit too (needs clang++ and g++). Exit 0 green, 1 red.
"""
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import build_layer  # noqa: E402
import layer_list  # noqa: E402


STATE = "struct PesState { unsigned long gpr[3]; };\n"
UNIT = STATE + """
void pes_fn_140001000(PesState& s) {
}
void pes_fn_140001010(PesState& s) {
  s.gpr[1] = 7;
}
void pes_fn_140001020(PesState& s) {
  pes_fn_140001000(s); pes_fn_140001010(s);
}
"""
PROGRAM = STATE + """
#include <cstdio>
void pes_fn_140001000(PesState&) { std::puts("the program's 1000"); }
void pes_fn_140001010(PesState&) { std::puts("the program's 1010"); }
void pes_fn_140001020(PesState& s);
int main() { PesState s{}; pes_fn_140001020(s); }
"""


def replaced():
    """What a program prints that defines two functions the unit holds and calls a third, which calls them."""
    with tempfile.TemporaryDirectory() as d:
        for name, text in (("unit.cc", build_layer.kept_apart(UNIT, {"140001000", "140001010"}, set(), set())), ("program.cc", PROGRAM)):
            with open(os.path.join(d, name), "w") as f:
                f.write(text)
        subprocess.run([*build_layer.COMPILE, "unit.cc"], cwd=d, check=True)
        subprocess.run(["ar", "rcs", "unit.a", "unit.o"], cwd=d, check=True)
        subprocess.run(["g++", "program.cc", "unit.a", "-o", "program"], cwd=d, check=True)
        printed = subprocess.run([os.path.join(d, "program")], capture_output=True, text=True, check=True).stdout.split("\n")[:-1]
        with open(os.path.join(d, "program.cc"), "a") as f:  # 1020 is nobody's to replace
            f.write("void pes_fn_140001020(PesState&) {}\n")
        twice = subprocess.run(["g++", "program.cc", "unit.o", "-o", "twice"], cwd=d, capture_output=True, text=True)
        return printed, "multiple definition" in twice.stderr


def translated_again():
    """For three lists one after the other (one address more that 1010 asked for, then one nobody asked for), whether 1010's group was translated."""
    done = []

    def translate_run(exe, run):
        done.append(run)
        return [("1000 called\n" if "0x140001000" in build_layer.listed_to_translator else "1000 missing\n", None)]

    def load_translator(exe, held):
        build_layer.listed_to_translator = held

    out = []
    kept = build_layer.translate_run, build_layer.load_translator
    build_layer.translate_run, build_layer.load_translator = translate_run, load_translator
    try:
        with tempfile.TemporaryDirectory() as d:
            for held in ({"0x140001010"}, {"0x140001010", "0x140001000"}, {"0x140001010", "0x140001000", "0x140001020"}):
                build_layer.hold(frozenset(held))
                before = len(done)
                _, result, _ = build_layer.kept_run("", d, "translator", ["140001010"])
                out.append((len(done) - before, result[0][0]))
    finally:
        build_layer.translate_run, build_layer.load_translator = kept
    return out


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
    printed, refused = replaced()
    check("a group is translated again when an address it asked for is new, and only then",
          translated_again() == [(1, "1000 missing\n"), (1, "1000 called\n"), (0, "1000 called\n")])
    check("a program's own function takes the place of PES's", printed == ["the program's 1000", "the program's 1010"])
    check("a function defined twice that is not to be replaced does not link", refused)
    check("the ball's step (PES_REPLACE) is one that is replaced", "140876360" in build_layer.replaced_functions())
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
