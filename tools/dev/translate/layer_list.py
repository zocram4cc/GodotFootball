#!/usr/bin/env python3
"""layer_list.py: layer_addresses.txt, the functions the library of a whole PES frame holds (tools/build_pes_layer.sh builds it).

One address a line (hex, sorted, each once) after a `# PES2021.exe` line: the hash of the file the addresses are of. They are no use for
another one, so every reader compares it (check_exe).

Usage: layer_list.py --exe PES2021.exe LAYER_DIR...   adds every LAYER_DIR/*/pes_fn_<VA>.cpp (more.py's output)
"""
import argparse
import fcntl
import hashlib
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "pes21_import"))
from lay_out import lay_out  # noqa: E402,F401 - with check_exe, what a translation needs of PES2021.exe

LAY_OUT = lay_out.__code__.co_filename  # what the laid file is made by

LIST = os.path.join(HERE, "layer_addresses.txt")
FUNCTION_FILE = re.compile(r"pes_fn_([0-9A-F]+)\.cpp")


def exe_id(path):
    """The SHA-256 of the file."""
    with open(path, "rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


def check_exe(exe, made_for):
    """Ends the program with one sentence unless exe is the PES2021.exe whose exe_id is made_for; made_for None takes any. Returns its id."""
    if not os.path.isfile(exe):
        raise SystemExit("there is no file %s: --exe takes PES2021.exe of your PES 2021" % exe)
    found = exe_id(exe)
    if made_for not in (None, found):
        raise SystemExit("%s is not the PES2021.exe the address list was made for: its hash is %s, the list's is %s" % (exe, found, made_for))
    return found


def read(path=LIST):
    """(the image_id the list was made for, its addresses in order)."""
    with open(path) as f:
        head, *lines = f.read().splitlines()
    made_for = re.fullmatch(r"# PES2021.exe ([0-9a-f]{64})", head)
    if not made_for:
        raise SystemExit("%s does not begin with the `# PES2021.exe` line" % path)
    before = ""
    for line in lines:
        if not re.fullmatch(r"1[0-9A-F]{8}", line) or line <= before:
            raise SystemExit("%s: %r is no address, or not above the one before it (%s)" % (path, line, before))
        before = line
    return made_for[1], lines


def add(exe, addresses, path=LIST):
    """Adds the addresses to the list (one made for exe, or none yet) and returns how many it lacked. One writer at a time."""
    folder = os.open(os.path.dirname(os.path.abspath(path)), os.O_RDONLY)
    try:
        fcntl.flock(folder, fcntl.LOCK_EX)
        made_for, held = read(path) if os.path.exists(path) else (None, [])
        made_for = check_exe(exe, made_for)
        whole = sorted(set(held) | set(addresses))
        with open(path + ".new", "w") as f:
            f.write("\n".join(["# PES2021.exe " + made_for] + whole) + "\n")
        os.replace(path + ".new", path)
    finally:
        os.close(folder)
    return len(whole) - len(held)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--exe", required=True, help="the PES2021.exe the layers were translated from")
    ap.add_argument("--list", default=LIST)
    ap.add_argument("layers", nargs="+", metavar="LAYER_DIR")
    args = ap.parse_args()
    found = {m[1] for layer in args.layers for _, _, names in os.walk(layer) for m in map(FUNCTION_FILE.fullmatch, names) if m}
    new = add(args.exe, found, args.list)
    print("%d addresses, %d of them new" % (len(read(args.list)[1]), new))


if __name__ == "__main__":
    main()
