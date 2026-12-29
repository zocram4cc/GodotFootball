#!/usr/bin/env python3
"""check_hooks.py LIBRARY: fails when pes_match takes over a translated function that the library was not built to leave to it.

Usage: python3 tools/dev/translate/check_hooks.py DIR/libpestranslated.a  (the build runs it before pes_match is linked)

build_layer.py writes the hooks it knew of into DIR/hooks.txt. A library without that file is from before it, and is not checked.
"""
import os
import sys

import build_layer


def missing(library, hooks):
    """The hooks the library was built without."""
    listing = os.path.join(os.path.dirname(os.path.abspath(library)), "hooks.txt")
    if not os.path.exists(listing):
        return []
    with open(listing) as f:
        return sorted(hooks - set(f.read().split()))


if __name__ == "__main__":
    new = missing(sys.argv[1], build_layer.hooks())
    if new:
        raise SystemExit("pes_match hooks functions the translated library was built without knowing of, so they may be inlined and the "
                         "hooks would do nothing: %s. Build the library again (tools/build_pes_layer.sh)." % " ".join(new))
