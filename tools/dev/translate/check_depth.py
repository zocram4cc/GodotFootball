#!/usr/bin/env python3
"""Functions written by hand that call PES's functions at another depth of the stack than PES does.

Some of PES's functions hand on bytes they never set: what an earlier call left on the stack. Such a byte is the same only if ours calls from where PES
calls: PES's own pushes and `sub rsp` below the entry (pes::StackRoom), or, for a call PES makes by a jump as its last act, from the entry itself.

  check_depth.py TEXTS [VA-LIST]    TEXTS: a folder with the translated functions, one VA.txt each
It is a list to look through, not a verdict: a module that lowers the stack in a template of its own, or in a header, is listed although it is right.
Prints for each: VA, name, file, PES's depth in bytes, and the calls made by a jump.
"""
import glob
import os
import re
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..")
REPLACE = re.compile(r"^PES_REPLACE\w*\(\s*(1[0-9A-F]{8})\s*,\s*\(?\s*(\w+)", re.M)
DEFINITION = r"^(?:template <[^>]*>\s*)?(?:inline |static )?void %s\(PesState& s\) *\{"
OWN_DEPTH = re.compile(r"StackRoom|gpr\[(?:RSP|kRsp|4)\]\s*[-+]?=[^=]")
LOWERS = re.compile(r"gpr\[(?:RSP|kRsp|4)\]\s*-=|StackRoom")
TOP = re.compile(r"^(?:template <[^>]*>\s*)?(?:(?:class|struct) (\w+)[^;{]*\{|[\w:<>,&* ]+? &?(\w+)\([^;{]*\)[^;{]*\{)", re.M)
CALL = re.compile(r"s\.gpr\[4\] -= 8; s\.wr\(s\.gpr\[4\], 0x[0-9A-F]+ULL, 8\);")
JUMP = re.compile(r"\{\s*(pes_fn_1[0-9A-F]{8})\(s\.lend")


def body_of(text, name):
    found = re.search(DEFINITION % name, text, re.M)
    if not found:
        return None
    at, depth = found.end(), 1
    while depth:
        depth += {"{": 1, "}": -1}.get(text[at], 0)
        at += 1
    return text[found.start():at]


def takers_of(text):
    """the file's own classes and functions that take room, themselves or through another: a function using one has its depth"""
    bodies = {}
    for found in TOP.finditer(text):
        at, depth = found.end(), 1
        while depth and at < len(text):
            depth += {"{": 1, "}": -1}.get(text[at], 0)
            at += 1
        bodies[found[1] or found[2]] = text[found.end():at]
    takers = {name for name, body in bodies.items() if LOWERS.search(body)}
    while True:
        more = {name for name, body in bodies.items() if name not in takers and uses(body, takers)}
        if not more:
            return takers
        takers |= more


def uses(body, names):
    return bool(names) and re.search(r"\b(?:%s)\b" % "|".join(map(re.escape, names)), body) is not None


def frame_of(translated):
    """(bytes below the entry at a call, number of calls, functions jumped to)"""
    first = CALL.search(translated)
    head = translated[:first.start()] if first else translated
    pushes = len(re.findall(r"s\.push\(", head))
    room = sum(int(n) for n in re.findall(r"_a = \(uint64_t\)\(s\.gpr\[4\]\), _b = (\d+)ULL, _r = \(_a - _b\)", head))
    return pushes * 8 + room, len(CALL.findall(translated)), JUMP.findall(translated)


def main():
    texts = sys.argv[1]
    only = set(open(sys.argv[2]).read().split()) if len(sys.argv) > 2 else None
    missing = 0
    for path in sorted(glob.glob(os.path.join(ROOT, "src/pes/*/*adapter*.cpp"))):
        text = open(path).read()
        takers = takers_of(text)
        for va, name in REPLACE.findall(text):
            file = os.path.join(texts, va + ".txt")
            if (only and va not in only) or not os.path.exists(file):
                continue
            body = body_of(text, name)
            bytes_, calls, jumps = frame_of(open(file).read())
            if calls + len(jumps) == 0 or body is None or OWN_DEPTH.search(body) or uses(body[body.index("{"):], takers):
                continue
            kind = "calls" if "CallFromPesFrame" in body or "Call<" in body or "Call(" in body else "passes on"
            missing += 1
            print(va, name, os.path.relpath(path, ROOT).split("/")[2], "%#x" % bytes_, kind, "jumps: " + " ".join(jumps) if jumps else "")
    print(missing, "without a depth of their own", file=sys.stderr)


if __name__ == "__main__":
    main()
