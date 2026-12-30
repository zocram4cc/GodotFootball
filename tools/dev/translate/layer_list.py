#!/usr/bin/env python3
"""layer_list.py: layer_addresses.txt, the functions the library of a whole PES frame holds (tools/build_pes_layer.sh builds it).

One address a line (hex, sorted, each once) after a `# image` line: the hash of the image the addresses are of. They are no use for
another one, so every reader compares it (check_image).

Usage: layer_list.py --exe PES_EXE LAYER_DIR...   adds every LAYER_DIR/*/pes_fn_<VA>.cpp (more.py's output)
"""
import argparse
import fcntl
import hashlib
import json
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
IMPORT_DIR = os.path.join(HERE, "..", "..", "pes21_import")
sys.path[:0] = [HERE, IMPORT_DIR]
import full_snapshot  # noqa: E402
import verify_image  # noqa: E402

LIST = os.path.join(HERE, "layer_addresses.txt")
FUNCTION_FILE = re.compile(r"pes_fn_([0-9A-F]+)\.cpp")
PAGE = full_snapshot.PAGE


def image_id(exe):
    """The hash of what PES2021.exe and every dump of the same game hold alike: all sections but .data (the game's variables) and .impdata (the
    packer writes a few bytes into some hundred of its pages at every start), the sites the game patches in itself, two flags it sets as it runs
    and its tables of Windows' functions taken as zero (image_hashes.json's masks)."""
    with open(os.path.join(IMPORT_DIR, "image_hashes.json")) as f:
        masks = {name: [(int(va, 16), size) for va, size in s.get("mask", ())] for name, s in json.load(f)["sections"].items()}
    whole = hashlib.sha256()
    for name, va, size in verify_image.section_bounds(exe):
        if name not in (".data", full_snapshot.IMPDATA.decode()):
            whole.update(("%s %x %x %s\n" % (name, va, size, verify_image.hash_range(exe, va, size, masks.get(name, ())))).encode())
    return whole.hexdigest()


def check_image(exe, made_for):
    """Ends the program with one sentence unless exe is the image whose image_id is made_for; made_for None takes any image. Returns its id."""
    if not os.path.isfile(exe):
        raise SystemExit("there is no file %s: --exe takes your PES2021.exe, or a dump of the running game (tools/pes21_import/README.md)" % exe)
    try:
        found = image_id(exe)
    except (SystemExit, struct.error, ValueError):  # verify_image's words for a file that is short or has no PE header
        raise SystemExit("%s is not an image of PES: --exe takes PES2021.exe or a dump of the running game (tools/pes21_import/dump_image.py)" % exe) from None
    if made_for not in (None, found):
        with open(os.path.join(IMPORT_DIR, "image_hashes.json")) as f:
            bad, missing = verify_image.verify(exe, json.load(f))
        differs = " (it differs in: %s)" % ", ".join(bad + missing) if bad + missing else ""
        raise SystemExit("%s is not from the PES2021.exe this was made from%s. That one carries the 4chan Cup's changes: an exe without them, another "
                         "version of PES, or an image taken of a modded game is refused." % (exe, differs))
    return found


def read(path=LIST):
    """(the image_id the list was made for, its addresses in order)."""
    with open(path) as f:
        head, *lines = f.read().splitlines()
    made_for = re.fullmatch(r"# image ([0-9a-f]{64})", head)
    if not made_for:
        raise SystemExit("%s does not begin with the `# image` line" % path)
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
        made_for = check_image(exe, made_for)
        whole = sorted(set(held) | set(addresses))
        with open(path + ".new", "w") as f:
            f.write("\n".join(["# image " + made_for] + whole) + "\n")
        os.replace(path + ".new", path)
    finally:
        os.close(folder)
    return len(whole) - len(held)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--exe", required=True, help="the image the layers were translated from")
    ap.add_argument("--list", default=LIST)
    ap.add_argument("layers", nargs="+", metavar="LAYER_DIR")
    args = ap.parse_args()
    found = {m[1] for layer in args.layers for _, _, names in os.walk(layer) for m in map(FUNCTION_FILE.fullmatch, names) if m}
    new = add(args.exe, found, args.list)
    print("%d addresses, %d of them new" % (len(read(args.list)[1]), new))


if __name__ == "__main__":
    main()
