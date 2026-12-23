#!/usr/bin/env python3
"""test_layer_list.py: the list of the functions the PES layer holds, and its update from a scratch layer.

An update adds every pes_fn_<VA>.cpp of the directories it is given: sorted, each once, what the list held before kept.
A list that is out of order, or that was made for another image, is refused and stays as it was. Exit 0 green, 1 red.
"""
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import test_image_identity  # noqa: E402  (its synthetic image)


def update(path, exe, *dirs):
    return subprocess.run([sys.executable, os.path.join(HERE, "layer_list.py"), "--exe", exe, "--list", path, *dirs],
                          capture_output=True, text=True)


def main():
    failed = []

    def check(name, ok):
        print(("ok   " if ok else "FAIL ") + name)
        if not ok:
            failed.append(name)

    with tempfile.TemporaryDirectory() as d:
        exe, path = os.path.join(d, "image.bin"), os.path.join(d, "list.txt")
        image = bytearray(test_image_identity.make_image(exe))
        for rel in ("a/one/pes_fn_140002000.cpp", "a/two/pes_fn_140001000.cpp", "b/more_00/pes_fn_140002000.cpp",
                    "b/more_01/pes_fn_144000000.cpp", "a/pes_dispatch_gen.cpp", "c/x/pes_fn_140001800.cpp"):
            os.makedirs(os.path.dirname(os.path.join(d, rel)), exist_ok=True)
            open(os.path.join(d, rel), "w").close()

        def addresses():
            with open(path) as f:
                return [line for line in f.read().splitlines() if not line.startswith("#")]

        r = update(path, exe, os.path.join(d, "a"), os.path.join(d, "b"))
        check("a new list holds each function of both layers once, sorted" + r.stderr[-300:],
              r.returncode == 0 and addresses() == ["140001000", "140002000", "144000000"])
        r = update(path, exe, os.path.join(d, "c"))
        check("a second update adds to it", r.returncode == 0 and
              addresses() == ["140001000", "140001800", "140002000", "144000000"])
        with open(path) as f:
            before = f.read()
        image[0x1000] ^= 1  # a code byte
        other = os.path.join(d, "other.bin")
        with open(other, "wb") as f:
            f.write(image)
        r = update(path, other, os.path.join(d, "a"))
        with open(path) as f:
            check("another image is refused, and the list is as it was", r.returncode != 0 and f.read() == before)
        with open(path, "w") as f:
            f.write(before + "140001000\n")
        r = update(path, exe, os.path.join(d, "a"))
        check("a list out of order is refused by line", r.returncode != 0 and "140001000" in r.stderr and "Traceback" not in r.stderr)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
