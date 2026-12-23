#!/bin/bash
# build_pes_layer.sh --exe FILE --out DIR [--jobs N]: DIR/libpestranslated.a, every function of a PES frame translated from the user's own
# image (docs/ports/pes-port-LayerBuild.md). GF_DIFF_PYTHON names a Python that has capstone.
exec "${GF_DIFF_PYTHON:-python3}" "$(dirname "${BASH_SOURCE[0]}")/dev/translate/build_layer.py" "$@"
