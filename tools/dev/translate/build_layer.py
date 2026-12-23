#!/usr/bin/env python3
"""build_layer.py: libpestranslated.a, every function of layer_addresses.txt translated from the user's image and compiled.

Usage: tools/build_pes_layer.sh --exe PES_EXE --out DIR [--jobs N]

DIR/units holds the generated C++ (several functions a file), DIR/obj an object for each, both named by the hash of what they are made
from. So a second run translates again only when the list, the image or the translator differ, and compiles only the units whose text, headers
or compiler differ. The generated text holds constants of the user's image: DIR is a build directory, never committed.
"""
import argparse
import concurrent.futures
import glob
import hashlib
import os
import re
import shutil
import subprocess
import sys
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import layer_list  # noqa: E402

REPO = os.path.join(HERE, "..", "..", "..")
RUNTIME = os.path.join(REPO, "src", "pes", "translated")  # the headers the generated code includes, and pes_native.cpp
LEDGER = os.path.join(HERE, "..", "ledger", "universe.json")  # pdata.py's function starts
COMPILE = ["clang++", "-std=c++20", "-O1", "-fPIE", "-w", "-I" + RUNTIME, "-c"]
UNIT_FUNCTIONS, UNIT_MAX = 64, 256


def digest(*parts):
    h = hashlib.sha256()
    for part in parts:
        part = part.encode() if isinstance(part, str) else part
        h.update(b"%d " % len(part) + part)
    return h.hexdigest()[:16]


def contents(paths):
    out = []
    for path in sorted(paths):
        with open(path, "rb") as f:
            out += [os.path.basename(path), f.read()]
    return out


def headers():
    """What the generated code includes."""
    return glob.glob(os.path.join(RUNTIME, "pes_*.hpp")) + glob.glob(os.path.join(RUNTIME, "*.inl"))


def wraps():
    """The symbols pes_match puts its own in front of (the linker's --wrap)."""
    with open(os.path.join(REPO, "CMakeLists.txt")) as f:
        return sorted(set(re.findall(r"LINKER:--wrap=(\w+)", f.read())))


def wrapped_functions():
    return frozenset(m[1] for m in map(re.compile(r"_Z16pes_fn_([0-9A-F]{9})R8PesState").fullmatch, wraps()) if m)


def groups(addresses, wrapped):
    """The addresses in runs of about UNIT_FUNCTIONS. An address's own value says whether a run ends with it, so a new address changes the
    run it falls in and no other (counted runs would all shift behind it). A wrapped function is a run of its own: --wrap redirects only
    the calls that come from other objects."""
    run = []
    for va in addresses:
        if va in wrapped:
            if run:
                yield run
            yield [va]
            run = []
            continue
        run.append(va)
        if zlib.crc32(va.encode()) % UNIT_FUNCTIONS == 0 or len(run) == UNIT_MAX:
            yield run
            run = []
    if run:
        yield run


DEFINITION = re.compile(r"^void (pes_fn_[0-9A-F]+\(PesState& s\) \{)", re.M)


def replaceable(text):
    """text with every function a weak symbol: a program that defines one itself has its own everywhere. Weak from the compiler on, not by
    objcopy afterwards: clang++ would have inlined it into its callers in the unit, or dropped a call it saw does nothing."""
    return DEFINITION.sub(r"[[gnu::weak]] void \1", text)


def load_translator(exe, held):
    global translate
    import driver

    def translate(va):
        """(the function's C++, None), or (None, why there is none)."""
        try:
            lines, why = driver.translate_one(va, "", exe, held, stubs=driver.MODEL_MAP)
        except Exception as e:  # noqa: BLE001 - named with its address, with every other one that fails
            return None, "%s: %r" % (va, e)
        return ("\n".join(lines) + "\n", None) if lines else (None, "%s: %s" % (va, " ".join(why)))


def translate_run(run):
    return [translate("0x" + va) for va in run]


def put(path, text):
    """Writes the file whole or not at all: an interrupted run leaves none that looks finished."""
    with open(path + ".new", "w") as f:
        f.write(text)
    os.replace(path + ".new", path)


def translated_units(exe, image, addresses, out, jobs):
    """The names of the units of the listed functions and their dispatch table; translates unless `units.txt` was made from the same input."""
    sources = [p for p in glob.glob(os.path.join(HERE, "*.py")) + glob.glob(os.path.join(HERE, "*.json"))
               if not os.path.basename(p).startswith(("test_", "results"))]
    wrapped = wrapped_functions()
    key = digest(image, *addresses, *sorted(wrapped), *contents(sources + [LEDGER]))
    listing = os.path.join(out, "units.txt")
    if os.path.exists(listing):
        with open(listing) as f:
            made_from, *units = f.read().split()
        if made_from == key and all(os.path.exists(os.path.join(out, "units", u + ".cc")) for u in units):
            return units
    import gen_dispatch
    units, failed, done = [], [], 0

    def unit(text):
        units.append(digest(text))
        path = os.path.join(out, "units", units[-1] + ".cc")
        if not os.path.exists(path):
            put(path, text)

    unit(gen_dispatch.text(addresses, gen_dispatch.natives()))  # first: it takes longest to compile
    held = frozenset("0x" + va for va in addresses)
    with concurrent.futures.ProcessPoolExecutor(jobs, initializer=load_translator, initargs=(exe, held)) as pool:
        for result in pool.map(translate_run, groups(addresses, wrapped)):
            failed += [why for _, why in result if why]
            unit(replaceable("".join(text for text, _ in result if text)))
            done += len(result)
            if len(units) % 50 == 0:
                print("translated %d of %d functions" % (done, len(addresses)), flush=True)
    if failed:
        raise SystemExit("%d listed addresses do not translate:\n%s" % (len(failed), "\n".join(failed[:20])))
    put(listing, "\n".join([key] + units) + "\n")
    print("translated %d functions into %d units" % (len(addresses), len(units)), flush=True)
    return units


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--exe", required=True, help="the dump of the running game (tools/pes21_import/README.md)")
    ap.add_argument("--out", required=True, help="the directory of the library and everything it is made from")
    ap.add_argument("--jobs", type=int, default=int(os.environ.get("CMAKE_BUILD_PARALLEL_LEVEL") or os.cpu_count()))
    args = ap.parse_args()
    made_for, addresses = layer_list.read()
    layer_list.check_image(args.exe, made_for)
    if not shutil.which(COMPILE[0]):
        raise SystemExit("there is no %s in PATH: the layer is compiled with it" % COMPILE[0])
    exe, out = os.path.abspath(args.exe), os.path.abspath(args.out)
    for d in ("units", "obj"):
        os.makedirs(os.path.join(out, d), exist_ok=True)

    units = translated_units(exe, made_for, addresses, out, args.jobs)
    with open(os.path.join(RUNTIME, "pes_native.cpp")) as f:
        native = f.read()
    units.append(digest(native))
    put(os.path.join(out, "units", units[-1] + ".cc"), native)

    compiler = subprocess.run([COMPILE[0], "--version"], capture_output=True, text=True, check=True).stdout
    built_with = digest(compiler, *COMPILE[1:5], *contents(headers()))
    objects = {u: "%s-%s.o" % (u, built_with) for u in units}
    todo = [u for u in units if not os.path.exists(os.path.join(out, "obj", objects[u]))]

    def compile_unit(u):
        target = os.path.join(out, "obj", objects[u])
        r = subprocess.run(COMPILE + ["-o", target + ".new", os.path.join(out, "units", u + ".cc")], capture_output=True, text=True)
        if r.returncode == 0:
            os.replace(target + ".new", target)
            return None
        return "units/%s.cc: %s" % (u, "\n".join([x for x in r.stderr.splitlines() if "error" in x][:3]) or "clang++ ended with %d" % r.returncode)

    failed = []
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        for n, why in enumerate(pool.map(compile_unit, todo), 1):
            failed += [why] if why else []
            if n % 50 == 0:
                print("compiled %d of %d units" % (n, len(todo)), flush=True)
    if failed:
        raise SystemExit("%d units do not compile:\n%s" % (len(failed), "\n".join(failed[:10])))

    library, members = os.path.join(out, "libpestranslated.a"), os.path.join(out, "members.txt")
    names = "\n".join(objects.values()) + "\n"
    if todo or not os.path.exists(library) or not os.path.exists(members) or open(members).read() != names:
        if os.path.exists(library + ".new"):
            os.remove(library + ".new")
        subprocess.run(["ar", "rcsD", library + ".new", *objects.values()], cwd=os.path.join(out, "obj"), check=True)
        os.replace(library + ".new", library)
        put(members, names)
    for d, wanted in (("units", {u + ".cc" for u in units}), ("obj", set(objects.values()))):
        for name in set(os.listdir(os.path.join(out, d))) - wanted:
            os.remove(os.path.join(out, d, name))
    print("%s: %d functions, %d of %d units compiled, %d bytes" % (library, len(addresses), len(todo), len(units), os.path.getsize(library)))


if __name__ == "__main__":
    main()
