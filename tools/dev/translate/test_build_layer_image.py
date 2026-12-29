#!/usr/bin/env python3
"""test_build_layer_image.py: tools/build_pes_layer.sh refuses an executable that is not the one the address list was made for.

A missing file, a file that is no image, and an image whose code differs each end it with one sentence, before it writes anything.
The game's own variables (.data) are not compared: every dump of the running game holds others. Exit 0 green, 1 red.
"""
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import layer_list  # noqa: E402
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
        image = bytearray(test_image_identity.make_image(image_path))
        with open(text_path, "w") as f:
            f.write("no image\n")
        for name, exe, says in (("a missing file", os.path.join(d, "absent"), "no file"),
                                ("a file that is no image", text_path, "not an image"),
                                ("an image with other code", image_path, "is not from the PES2021.exe this was made from")):
            r = subprocess.run(["bash", COMMAND, "--exe", exe, "--out", out], capture_output=True, text=True,
                               env={**os.environ, "GF_DIFF_PYTHON": sys.executable})
            check("%s is refused in one line that says so: %s" % (name, r.stderr.strip()[-300:]),
                  r.returncode != 0 and len(r.stderr.strip().splitlines()) == 1 and says in r.stderr and not os.path.exists(out))
        made_for = layer_list.image_id(image_path)
        image[0x4000] ^= 1  # .data
        with open(image_path, "wb") as f:
            f.write(image)
        check("other values of the game's variables are the same image", layer_list.image_id(image_path) == made_for)
        image[0x5000] ^= 1  # .impdata
        with open(image_path, "wb") as f:
            f.write(image)
        check("what the packer writes into .impdata at a start is the same image", layer_list.image_id(image_path) == made_for)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
