#!/usr/bin/env python3
"""check_calls.py LAYER_DIR: fails when code by hand calls a PES function with fewer arguments than the function reads.

Usage: python3 tools/dev/translate/check_calls.py DIR   (DIR is build_layer.py's --out, with units/ in it)

An argument left out does not show in pes_match_check as long as the register happens to hold something harmless. Here the translated function is
read: an argument register counts as read when a line uses it and no line above, on whatever branch, has written it. Only the first four arguments
are looked at, and nothing behind a function's first call, so silence is no proof.
"""
import glob
import os
import re
import sys

import build_layer

PLACE = {1: 0, 2: 1, 8: 2, 9: 3}  # rcx rdx r8 r9; a float goes in xmm0 to xmm3 by the same places
BODY = 400  # letters of a function of the file's own in which its call is looked for
DEEPEST = 12  # calls followed when a function hands its own arguments on
FUNCTION = re.compile(r"^void pes_(?:fn|generated)_([0-9A-F]{9})\(PesState& s\) \{\n(.*?)^\}", re.S | re.M)
CALL = re.compile(r"\bCall(?:FromPesFrame)?(?:<[\w:]+>)?\(\s*[\w.]*\bs_?\s*,\s*(?:[\w:]*::)?pes_fn_([0-9A-F]{9})\b")
# A function or lambda of the file's own that takes the PES function to call; its name and that of the parameter.
OWN = re.compile(r"\b(\w+)(?: = \[&\])?\((?:[^(){};]*,\s*)?void \(\*(\w+)\)\(PesState&\)[^(){};]*\)[^(){};]*\{")
NAMED = re.compile(r"\bpes_fn_([0-9A-F]{9})\b(?!\(PesState)")
COMMENT = re.compile(r"//[^\n]*")
CALLED = re.compile(r"\bpes_(?:fn|generated)_([0-9A-F]{9})\(s(?:\)|\.lend<)")  # build_layer.py lends registers to a callee
CONVERTED = re.compile(r"(s\.setv\((\d+), PES_SSE\(\"cvt\w+\", )s\.v\(\2\)")  # of the register it goes to, only the upper part is kept
SAVED = re.compile(r"\s*s\.(?:push\(|wr\(\(\(s\.gpr\[4\]\))")  # a register put on the stack is not a use of it
ZEROED = re.compile(r"gpr\[(\d+)\](?: >> 0)?\)*\)? \^ .*gpr\[\1\]|xorp[sd]")
LOW_BYTE = re.compile(r"s\.gpr\[(\d+)\] = \(s\.gpr\[\1\] & 0xFFFFFFFFFFFF(?:FF00|0000)(?:ULL)?\)")
WRITES_GPR = re.compile(r"s\.gpr\[(\d+)\] = ")
WRITES_XMM = re.compile(r"s\.xmm\[(\d+)\]\[\d\] = |s\.setv\((\d+),|s\.set_x_f(?:32|64)\((\d+),")
READS_XMM = re.compile(r"s\.(?:x_f(?:32|64)|v)\((\d+)\)|s\.xmm\[(\d+)\]\[\d\](?! = )")


class Reads:
    def __init__(self, bodies):
        self.bodies, self.known = bodies, {}

    def of(self, va, depth=0):
        """{("int" or "float", place)} the function takes from its caller."""
        if va in self.known:
            return self.known[va]
        if va not in self.bodies or depth > DEEPEST:
            return set()
        self.known[va] = got = set()
        untouched = {(kind, place) for kind in ("int", "float") for place in range(4)}
        for line in self.bodies[va].splitlines():
            if line.lstrip().startswith("//"):
                continue
            if not SAVED.match(line) and not ZEROED.search(line):
                used = WRITES_GPR.sub(" ", LOW_BYTE.sub(" ", line))
                got |= {("int", PLACE.get(int(r))) for r in re.findall(r"s\.gpr\[(\d+)\]", used)} & untouched
                got |= {("float", int(a or b)) for a, b in READS_XMM.findall(CONVERTED.sub(r"\1", line))} & untouched
            called = CALLED.search(line)
            if called:
                got |= self.of(called.group(1), depth + 1) & untouched
                break
            untouched -= {("int", PLACE.get(int(r))) for r in WRITES_GPR.findall(line)}
            untouched -= {("float", int(next(filter(None, m)))) for m in WRITES_XMM.findall(line)}
        return got


def arguments(text, at):
    """How many arguments follow the function's name, up to the bracket that ends the call. "more..." counts for none."""
    depth, count, some = 1, 0, False
    for i, c in enumerate(text[at:]):
        if c in "([{":
            depth += 1
        elif c in ")]}":
            depth -= 1
        if depth == 0:
            break
        if c == "," and depth == 1:
            count += some
            some = False
        elif c == "." and text.startswith("...", at + i):
            some = False
            break
        elif not c.isspace():
            some = True
    return count + some


def calls(text):
    """[(start, PES function, arguments given)] of the calls whose form can be read."""
    found = {m.start(1): (m.group(1), arguments(text, m.end())) for m in CALL.finditer(text)}
    for own in OWN.finditer(text):
        name, parameter = own.groups()
        inner = re.compile(r"\b\w+(?:<[\w:]+>)?\((?:\s*[\w.]+\s*,)?\s*%s\b" % parameter).search(text, own.end(), own.end() + BODY)
        if not inner:
            continue
        rest = text[inner.end():text.index(";", inner.end())]
        adds, hands_on = arguments(text, inner.end()), "..." in rest
        for m in re.finditer(r"\b%s(?:<[\w:]+>)?\((?:\s*[\w.]+\s*,)?\s*pes_fn_([0-9A-F]{9})\b" % name, text):
            found.setdefault(m.start(1), (m.group(1), adds + (arguments(text, m.end()) if hands_on else 0)))
    return [(at, *found[at]) for at in sorted(found)]

def without_comments(text):
    return COMMENT.sub("", text)

def counted(sources):
    """(calls looked at, calls in a form that cannot be read)"""
    looked_at = sum(len(calls(without_comments(text))) for _, text in sources)
    return looked_at, sum(len(NAMED.findall(without_comments(text))) for _, text in sources) - looked_at

def short_calls(sources, reads):
    """[(file, line, function, given, [what is missing])]"""
    found = []
    for name, text in sources:
        text = without_comments(text)
        for at, function, given in calls(text):
            missing = sorted((place, kind) for kind, place in reads.of(function) if place >= given)
            if missing:
                found.append((name, text.count("\n", 0, at) + 1, function, given, missing))
    return found


def main(layer):
    bodies = {}
    for unit in glob.glob(os.path.join(layer, "units", "*.cc")):
        with open(unit, errors="replace") as f:
            bodies.update(FUNCTION.findall(f.read()))
    if not bodies:
        raise SystemExit("no translated functions in %s/units" % layer)
    root = os.path.join(build_layer.REPO, "src", "pes")
    sources = []
    for name in sorted(glob.glob(os.path.join(root, "**", "*.[ch]pp"), recursive=True)):
        if os.sep + "translated" + os.sep not in name:
            with open(name) as f:
                sources.append((os.path.relpath(name, build_layer.REPO), f.read()))
    looked_at, unread = counted(sources)
    found = short_calls(sources, Reads(bodies))
    for name, line, va, given, missing in found:
        print("%s:%d: 0x%s gets %d arguments, but reads also %s" % (name, line, va, given, ", ".join("number %d (%s)" % (p + 1, k) for p, k in missing)))
    print("%d calls of PES's functions, %d with an argument missing; %d more in a form this cannot read" % (looked_at, len(found), unread))
    return 1 if found else 0


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    sys.exit(main(sys.argv[1]))
