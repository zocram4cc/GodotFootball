#!/usr/bin/env python3
"""build_layer.py: libpestranslated.a, every function of layer_addresses.txt translated from the user's image and compiled.

Usage: tools/build_pes_layer.sh --exe PES_EXE --out DIR [--jobs N] [--windows] [--by-lookup] [--cxxflags FLAGS]

By default a function's registers are its own locals and memory is plain loads and stores, at -O2 (pes_regs.hpp), and a direct call
moves only the registers its callee needs (regsets.py). --by-lookup builds the slower form at -O1, every access through PesMem and
every register moved, for the check builds, which compare what is read and written. --cxxflags adds compiler flags, for speed
measurements.

DIR/units holds the generated C++ (several functions a file), DIR/obj an object for each, both named by the hash of what they are made
from; DIR/runs keeps the translation of each group of functions with what it asked of the list. So a second run translates only the groups a
change of the list touches (all of them when the image or the translator differ), and compiles only the units whose text, headers or compiler
differ. The generated text holds constants of the user's image: DIR is a build directory, never committed.
"""
import argparse
import concurrent.futures
import functools
import glob
import hashlib
import json
import lzma
import os
import re
import shutil
import subprocess
import sys
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import layer_list  # noqa: E402
import pes_image  # noqa: E402  (layer_list puts its folder on the path)
import regsets  # noqa: E402

REPO = os.path.join(HERE, "..", "..", "..")
RUNTIME = os.path.join(REPO, "src", "pes", "translated")  # the headers the generated code includes, and pes_native.cpp
COMPILE = ["clang++", "-std=c++20", "-fPIE", "-w", "-I" + RUNTIME, "-c"]
PLAIN_FLAGS, BY_LOOKUP_FLAGS = ["-O2", "-DPES_IDENTITY_MEMORY"], ["-O1"]
FOR_WINDOWS = ["--target=x86_64-w64-mingw32"]  # with MinGW-w64's headers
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


INCLUDE = re.compile(r'^#include "(\w+\.(?:hpp|inl))"', re.M)


@functools.lru_cache(None)
def included(names):
    """The runtime headers a text that includes names reads, theirs included."""
    out, todo = set(), set(names)
    while todo:
        path = os.path.join(RUNTIME, todo.pop())
        if path not in out:
            out.add(path)
            with open(path) as f:
                todo |= set(INCLUDE.findall(f.read()))
    return frozenset(out)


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


OWN_FUNCTION = re.compile(r"^(?:void pes_fn_([0-9A-F]{9})\(PesState& \w*\) \{|PES_(?:REPLACE(?:_ANSWERS(?:_A_FLOAT)?|_ORDERS)?|GUARDED)\(([0-9A-F]{9})[,)])", re.M)


def replaced_functions():
    """The functions pes_match defines itself: in its own files, and by PES_REPLACE (src/pes/pes_replace.hpp) in a directory's pes_adapter.cpp,
    or by PES_GUARDED (src/pes/guarded/guarded.hpp)."""
    out = set()
    for path in glob.glob(os.path.join(REPO, "apps", "*.cpp")) + glob.glob(os.path.join(REPO, "src", "pes", "*", "pes_adapter.cpp")) + \
            glob.glob(os.path.join(REPO, "src", "pes", "packed_makers", "not_in_the_exe.cpp")) + \
            glob.glob(os.path.join(REPO, "src", "pes", "guarded", "*.cpp")):
        with open(path) as f:
            out |= {a or b for a, b in OWN_FUNCTION.findall(f.read())}
    return frozenset(out)



BOOT = os.path.join(REPO, "apps", "pes_match_boot.cpp")
BOOT_EFFECTS = os.path.join(REPO, "apps", "pes_match_boot_effects.def")
WRITTEN = re.compile(r"\{0x([0-9A-F]{9}), pes_fn_([0-9A-F]{9}),")
EFFECT = re.compile(r"^EFFECT\(([0-9A-F]{9}), ([0-9A-F]{9}),", re.M)
NETWORK = re.compile(r"\bkCode\[\] = \{((?:\{0x[0-9A-F]+, 0x[0-9A-F]+\},? ?)+)\}")


def written_over():
    """What pes_match_boot.cpp names of the functions whose entry PutInOurs writes a jump over: the addresses (hex) of kWrittenAnew
    and its effects, and the address ranges whose scrambled functions Network() takes."""
    with open(BOOT) as f:
        boot = f.read()
    with open(BOOT_EFFECTS) as f:
        effects = EFFECT.findall(f.read())
    listed = [theirs for va, theirs in WRITTEN.findall(boot)]
    ranges = NETWORK.search(boot)
    if not listed or not effects or not ranges:
        raise SystemExit("build_layer.py no longer reads the lists of pes_match_boot.cpp (kWrittenAnew, its effects, Network's kCode)")
    ranges = [(int(low, 16), int(high, 16)) for low, high in re.findall(r"\{0x([0-9A-F]+), 0x([0-9A-F]+)\}", ranges[1])]
    return frozenset(listed) | frozenset(va for pair in effects for va in pair), ranges


def scrambled(exe, ranges):
    """The scrambled functions of the ranges, and where each jumps to, as Network() finds them in the image."""
    low, high, out = 0x143A00000, 0x15B952000, set()  # ScrambledAt, kPesCodeHigh
    with pes_image.Image(exe) as f:
        for first, end in ranges:
            f.seek(first - 0x140000000)  # as in memory: a place is an address from the image's base
            code = f.read(end - first + 5)
            for at in range(0, min(end - first, len(code) - 4), 16):
                if code[at] == 0xE9:
                    to = first + at + 5 + int.from_bytes(code[at + 1:at + 5], "little", signed=True)
                    if low <= to < high:
                        out |= {"%X" % (first + at), "%X" % to}
    return out


def patched_functions(exe):
    """The addresses (hex) whose entry is written over at run time. With PES_BOOT_SKIP, the file of functions a start of PES's own
    skips, its addresses too."""
    listed, ranges = written_over()
    skip, path = set(), os.environ.get("PES_BOOT_SKIP")
    if path:
        with open(path) as f:
            skip = {"%X" % int(line.split()[0], 16) for line in f if line.strip()}
    return listed | scrambled(exe, ranges) | skip


def hooks(exe=None):
    """Every function pes_match takes over, one word each: its own definitions, the wrapped ones, the ones it writes a jump over. A
    layer built without knowing of one may have inlined it into its callers, and then the hook does nothing. Without the image the
    ranges of Network() stand for its functions."""
    listed, ranges = written_over()
    named = replaced_functions() | wrapped_functions() | listed
    return named | ({"%X-%X" % r for r in ranges} | (patched_functions(exe) if exe else set()))


# A patched function: never inlined, nothing learnt from its body by a caller, and five bytes at its entry for the jump.
PATCHED = "gnu::noinline, clang::optnone, gnu::patchable_function_entry(5)"


def kept_apart(text, replaced, wrapped, patched):
    """text with the hooked functions out of the compiler's reach. Replaced ones are weak symbols, so the program's own definition is
    everybody's: weak from the compiler on, not by objcopy afterwards, or clang++ would have inlined it into its callers in the unit,
    or dropped a call it saw does nothing. A call of a wrapped one that was inlined cannot be redirected by --wrap."""
    attributes = {}
    for functions, what in ((replaced, "gnu::weak"), (wrapped, "gnu::noinline"), (patched, PATCHED)):
        for va in functions:
            attributes.setdefault(va, []).append(what)
    return re.sub(r"^void (?=pes_fn_([0-9A-F]{9})\(PesState& s\) \{)",
                  lambda m: "[[%s]] void " % ", ".join(attributes[m[1]]) if m[1] in attributes else m[0], text, flags=re.M)


def kept_table(addresses):
    """The unit that tells the program which functions were kept apart: PutIn asks before it writes a jump."""
    return ("#include <algorithm>\n#include <cstdint>\n#include <iterator>\nbool pes_layer_kept_apart(uint64_t va) {\n"
            "  static constexpr uint64_t kKept[] = {%s};\n  return std::binary_search(std::begin(kKept), std::end(kKept), va);\n}\n"
            % ", ".join("0x%XULL" % va for va in sorted(int(a, 16) for a in addresses)))


def profile_flags(profile, out):
    """The flags that build the layer as trained by `profile` (train_layer.py's file), or none, with one line that says why."""
    with lzma.open(profile) as f:
        text = f.read()
    indexed = os.path.join(out, "profile-%s.profdata" % digest(text.decode()))
    flag = "-fprofile-use=" + indexed
    try:
        if not os.path.exists(indexed):
            tool = subprocess.run([COMPILE[0], "-print-prog-name=llvm-profdata"], capture_output=True, text=True, check=True).stdout.strip()
            subprocess.run([tool, "merge", "-o", indexed + ".new", "-"], input=text, capture_output=True, check=True)
            os.replace(indexed + ".new", indexed)
        subprocess.run([COMPILE[0], flag, "-Werror", "-x", "c++", "-c", os.devnull, "-o", os.devnull], capture_output=True, check=True)
    except (OSError, subprocess.CalledProcessError) as why:
        said = getattr(why, "stderr", None) or str(why)
        said = said.decode(errors="replace") if isinstance(said, bytes) else said
        print("building without the profile %s: %s" % (os.path.basename(profile), said.strip().splitlines()[0]), flush=True)
        return []
    return [flag]


def load_translator(exe, held):
    global translate
    import driver

    def translate(va):
        """(the function's C++, None), or (None, why there is none)."""
        try:
            lines, why = driver.translate_one(va, "", exe, held, stubs=driver.MODEL_MAP, locals_form=in_locals)
        except Exception as e:  # noqa: BLE001 - named with its address, with every other one that fails
            return None, "%s: %r" % (va, e)
        return ("\n".join(lines) + "\n", None) if lines else (None, "%s: %s" % (va, " ".join(why)))


OUTSIDE_CALL = re.compile(r"/\*OUT-OF-SET CALL (0x[0-9A-F]+)\*/")


def outside_calls(exe, text):
    """The functions text calls that its set lacks. Such a call is written without its return address, so where a match grows the function at
    run time it goes on with a shifted stack. A target that is no code is a call in the packer's decoys, and stays the abort it is."""
    import driver
    import xlate
    spans = [(driver.CODE_LO, driver.CODE_HI), *xlate.COMPUTED_RET_RANGES]
    return sorted(t for t in set(OUTSIDE_CALL.findall(text)) if any(lo <= int(t, 16) < hi for lo, hi in spans)
                  and (xlate.capstone_decode(exe, int(t, 16)) or xlate.body_holding(exe, int(t, 16))))


def translate_run(exe, run):
    out = []
    for va in run:
        text, why = translate("0x" + va)
        outside = outside_calls(exe, text) if text else []
        out.append((None, "0x%s calls %s, not in the list: grow_layer.py --exe PES_EXE %s adds it" % (va, " ".join(outside), " ".join(outside)))
                   if outside else (text, why))
    return out


class Asked:
    """The list as the translator sees it: only `in` (another use of it is an error), and every answer is kept."""

    def __init__(self, held):
        self.held, self.answers = held, {}

    def __contains__(self, va):
        self.answers[va] = va in self.held
        return self.answers[va]


in_locals = False  # --locals, set in every translating process


def hold(held, locals_form=False):
    global listed, in_locals
    listed, in_locals = held, locals_form


def facts_of(run):
    """What regsets needs of each function of the run just translated (in_locals)."""
    if not in_locals:
        return [None] * len(run)
    import xlate
    return [xlate.FACTS.pop(int(va, 16), None) for va in run]


def kept_run(exe, runs_dir, made_by, run):
    """(name, translate_run's result, facts_of(run)), from runs_dir if this translator made it and the list still answers what it asked as it did then."""
    name = digest(made_by, *run) + ".json"
    path = os.path.join(runs_dir, name)
    if os.path.exists(path):
        with open(path) as f:
            kept = json.load(f)
        if all((va in listed) == answer for va, answer in kept["asked"].items()):
            return name, [(text, None) for text in kept["texts"]], kept["facts"]
    asked = Asked(listed)
    load_translator(exe, asked)
    result = translate_run(exe, run)
    facts = facts_of(run)
    if not any(why for _, why in result):
        put(path, json.dumps({"asked": asked.answers, "texts": [text for text, _ in result], "facts": facts}))
    return name, result, facts


def narrowed(results, runs, full):
    """The results with every direct call moving only what its callee needs (regsets). full: the addresses (hex) that take all."""
    functions = {}
    for run, (_, _, facts) in zip(runs, results):
        for va, fact in zip(run, facts):
            functions[int(va, 16)] = (None, 0) if fact is None or va in full else tuple(fact)
    found = regsets.summaries(functions)
    return [(name, [(text and regsets.narrow(text, found), why) for text, why in result], facts) for name, result, facts in results]


def put(path, text):
    """Writes the file whole or not at all: an interrupted run leaves none that looks finished."""
    with open(path + ".new", "w") as f:
        f.write(text)
    os.replace(path + ".new", path)


def translated_units(exe, image, addresses, out, jobs, locals_form=False):
    """The names of the units of the listed functions and their dispatch table; translates unless `units.txt` was made from the same input."""
    sources = [p for p in glob.glob(os.path.join(HERE, "*.py")) + glob.glob(os.path.join(HERE, "*.json"))
               if not os.path.basename(p).startswith("test_")]
    wrapped, replaced = wrapped_functions(), replaced_functions()
    unknown = replaced - set(addresses)
    if unknown:
        raise SystemExit("pes_match replaces functions that are not in the address list: %s" % " ".join(sorted(unknown)))
    # The file's size tells PES2021.exe from a dump of the running game: their image ids are alike, some functions of theirs are not.
    patched = patched_functions(exe)
    made_by = digest(image, str(os.path.getsize(exe)), *contents(sources + [os.path.join(HERE, "function_starts.txt")]), *(["locals"] if locals_form else []))
    key = digest(made_by, *addresses, *sorted(wrapped), " ".join(sorted(replaced)), " ".join(sorted(patched)))
    listing = os.path.join(out, "units.txt")
    if os.path.exists(listing):
        with open(listing) as f:
            made_from, *units = f.read().split()
        if made_from == key and all(os.path.exists(os.path.join(out, "units", u + ".cc")) for u in units):
            return units
    import gen_dispatch
    units, failed, done, originals = [], [], 0, []

    def unit(text):
        units.append(digest(text))
        path = os.path.join(out, "units", units[-1] + ".cc")
        if not os.path.exists(path):
            put(path, text)

    unit(gen_dispatch.text(addresses, gen_dispatch.natives()))  # first: it takes longest to compile
    held = frozenset("0x" + va for va in addresses)
    runs_dir, names = os.path.join(out, "runs"), set()
    with concurrent.futures.ProcessPoolExecutor(jobs, initializer=hold, initargs=(held, locals_form)) as pool:
        runs = list(groups(addresses, wrapped))
        results = []
        for run, result in zip(runs, pool.map(functools.partial(kept_run, exe, runs_dir, made_by), runs)):
            results.append(result)
            done += len(run)
            if len(results) % 50 == 0:
                print("translated %d of %d functions" % (done, len(addresses)), flush=True)
        if locals_form:
            results = narrowed(results, runs, replaced | wrapped | patched)
        for run, (name, result, _) in zip(runs, results):
            names.add(name)
            failed += [why for _, why in result if why]
            unit(kept_apart("".join(text for text, _ in result if text), replaced, wrapped, patched))
            originals += [text.replace("\nvoid pes_fn_%s(PesState& s) {" % va, "\nvoid pes_generated_%s(PesState& s) {" % va)
                          for va, (text, _) in zip(run, result) if va in replaced and text]
    if failed:
        raise SystemExit("%d listed functions cannot be in the layer:\n%s" % (len(failed), "\n".join(failed[:20])))
    unit("".join(originals))  # PES's side of the check build (pes_replace.hpp)
    unit(kept_table(replaced | wrapped | patched))
    for name in set(os.listdir(runs_dir)) - names:
        os.remove(os.path.join(runs_dir, name))
    put(listing, "\n".join([key] + units) + "\n")
    print("translated %d functions into %d units" % (len(addresses), len(units)), flush=True)
    return units


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--exe", required=True, help="your PES2021.exe, or a dump of the running game (tools/pes21_import/README.md)")
    ap.add_argument("--out", required=True, help="the directory of the library and everything it is made from")
    ap.add_argument("--jobs", type=int, default=int(os.environ.get("CMAKE_BUILD_PARALLEL_LEVEL") or os.cpu_count()))
    ap.add_argument("--windows", action="store_true", help="for a pes_match.exe, compiled here with MinGW-w64's headers")
    ap.add_argument("--cxxflags", default="", help="more flags for the compiler, after the build's own (a later -O wins)")
    ap.add_argument("--by-lookup", action="store_true", help="every access through PesMem, for the check builds (slower)")
    ap.add_argument("--profile", help="a training match's counts (train_layer.py): a faster layer; left out if this clang cannot read it")
    args = ap.parse_args()
    target_flags, archiver = (FOR_WINDOWS, "x86_64-w64-mingw32-ar") if args.windows else ([], "ar")
    more = (BY_LOOKUP_FLAGS if args.by_lookup else PLAIN_FLAGS) + args.cxxflags.split()
    made_for, addresses = layer_list.read()
    layer_list.check_image(args.exe, made_for)
    if not shutil.which(COMPILE[0]):
        raise SystemExit("there is no %s in PATH: the layer is compiled with it" % COMPILE[0])
    exe, out = os.path.abspath(args.exe), os.path.abspath(args.out)
    for d in ("units", "obj", "runs"):
        os.makedirs(os.path.join(out, d), exist_ok=True)

    if args.profile and not args.by_lookup:
        more += profile_flags(args.profile, out)
    put(os.path.join(out, "hooks.txt"), "".join(va + "\n" for va in sorted(hooks(exe))))
    units = translated_units(exe, made_for, addresses, out, args.jobs, not args.by_lookup)
    with open(os.path.join(RUNTIME, "pes_native.cpp")) as f:
        native = f.read()
    units.append(digest(native))
    put(os.path.join(out, "units", units[-1] + ".cc"), native)

    compiler = subprocess.run([COMPILE[0], "--version"], capture_output=True, text=True, check=True).stdout

    def built_with(u):
        with open(os.path.join(out, "units", u + ".cc")) as f:
            return with_headers(frozenset(INCLUDE.findall(f.read())))

    @functools.lru_cache(None)
    def with_headers(names):
        return digest(compiler, *COMPILE[1:4], *target_flags, *more, *contents(included(names)))

    objects = {u: "%s-%s.o" % (u, built_with(u)) for u in units}
    todo = [u for u in units if not os.path.exists(os.path.join(out, "obj", objects[u]))]

    def compile_unit(u):
        target = os.path.join(out, "obj", objects[u])
        r = subprocess.run(COMPILE + target_flags + more + ["-o", target + ".new", os.path.join(out, "units", u + ".cc")], capture_output=True, text=True)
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
        subprocess.run([archiver, "rcsD", library + ".new", *objects.values()], cwd=os.path.join(out, "obj"), check=True)
        os.replace(library + ".new", library)
        put(members, names)
    for d, wanted in (("units", {u + ".cc" for u in units}), ("obj", set(objects.values()))):
        for name in set(os.listdir(os.path.join(out, d))) - wanted:
            os.remove(os.path.join(out, d, name))
    print("%s: %d functions, %d of %d units compiled, %d bytes" % (library, len(addresses), len(todo), len(units), os.path.getsize(library)))


if __name__ == "__main__":
    main()
