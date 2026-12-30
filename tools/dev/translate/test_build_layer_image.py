#!/usr/bin/env python3
"""test_build_layer_image.py: tools/build_pes_layer.sh refuses an executable that is not the one the address list was made for.

A missing file, a file that is no program, and another program each end it with one sentence, before it writes anything. Exit 0 green, 1 red.
"""
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import test_image_identity  # noqa: E402  (its synthetic image)

COMMAND = os.path.join(HERE, "..", "..", "build_pes_layer.sh")


def main():
    failed = []

    def check(name, ok):
        print(("ok   " if ok else "FAIL ") + name)
        if not ok:
            failed.append(name)

    with tempfile.TemporaryDirectory() as d:
        image_path, text_path, out = (os.path.join(d, n) for n in ("image.bin", "notes.txt", "out"))
        test_image_identity.make_image(image_path)
        with open(text_path, "w") as f:
            f.write("no image\n")
        for name, exe, says in (("a missing file", os.path.join(d, "absent"), "no file"),
                                ("another file", text_path, "is not the PES2021.exe"),
                                ("an image with other code", image_path, "is not the PES2021.exe this was made from")):
            r = subprocess.run(["bash", COMMAND, "--exe", exe, "--out", out], capture_output=True, text=True,
                               env={**os.environ, "GF_DIFF_PYTHON": sys.executable})
            check("%s is refused in one line that says so: %s" % (name, r.stderr.strip()[-300:]),
                  r.returncode != 0 and len(r.stderr.strip().splitlines()) == 1 and says in r.stderr and not os.path.exists(out))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
