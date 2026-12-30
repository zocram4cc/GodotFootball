#!/usr/bin/env python3
"""insn_check.py: the translator's instruction semantics against the real CPU.

A function's own diff proves only the blocks its cases reached. Every translated function is a sequence of the same few
hundred instruction forms (mnemonic plus operand kinds and widths), so this checks each form once, on the CPU itself:
real encodings of the form are taken from the in-scope functions, each one runs natively at its own address in a private
mapping of the user's image, and xlate's C++ for it runs from the same registers, flags and memory. Every register, xmm,
memory byte and architecturally defined flag (OF SF ZF CF PF) must match, over many random and edge-case states.

What it does not cover: control flow (listed at the end of the run), the baked image tables, the import and stub models,
and which flags live_flags drops as never read. Those keep their own tests.

Usage: insn_check.py --image PES_EXE --out-dir BUILD [--samples N] [--trials N] [--only MNEMONIC ...] [--cxx CXX]
Exit 1 on any mismatching form or any form the translator does not implement.
"""
import argparse
import collections
import inspect
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import buildcache  # noqa: E402
import driver  # noqa: E402
import layer_list  # noqa: E402
import xlate  # noqa: E402
import pes_image  # noqa: E402  (xlate puts its folder on the path)

MAIN_CPP = os.path.join(HERE, "insn_check_main.cpp")
# Control flow and system instructions: no register-level effect a straight-line comparison can show, or not repeatable.
NOT_COMPARED = re.compile(r"^(j\w+|call|ret|loop\w*|int3|int|hlt|rdtscp?|ud2|syscall|pause|prefetch(?!w)\w+|xgetbv|in|out\w*|"
                          r"ins\w*|iretd?|retf\w*|wait|f\w+)$")
# Forms no listed function has (CPUID, STMXCSR, LDMXCSR).
EXTRA_VAS = ["0x14016C140", "0x1422D2470", "0x1422D272C"]
# Forms left as a stop on purpose: (mnemonic, number of operands): why. A stop is __builtin_trap, never a wrong value.
LEFT_AS_STOPS = {
    ("vfmaddps", 4): "AMD's FMA4, which hardly any CPU runs, this one not either: nothing to compare with. Only 0x14237F570, in the solver of a stadium's light, holds it,"
                     " behind PES's CPU test (0x142391570) and the library's own switch, which pes_match sets (GEO_DISABLE_FMA4, the byte 0x143AB3170): its SSE code runs",
}
SHIFTS = ("shl", "shr", "sar", "rol", "ror", "rcl", "rcr", "shld", "shrd", "sal")
FLAGS = ("OF", "SF", "ZF", "CF", "PF")


def layer_vas():
    """The layer's functions in the game's own code. What the list holds beyond it is the packer's, where a decode runs through data."""
    return ["0x" + va for va in layer_list.read()[1] if driver.CODE_LO <= int(va, 16) < driver.CODE_HI]


def form_of(ins):
    """(mnemonic, operand kinds): r8/r8h/r16/r32/r64/x128 registers, i immediates, m<bits> memory, gs for a TEB operand."""
    from capstone import x86
    kinds = []
    for o in ins.operands:
        if o.type == x86.X86_OP_REG:
            name = ins.reg_name(o.reg)
            kinds.append("x" if name.startswith("xmm") else "r%d%s" % (o.size * 8, "h" if name in ("ah", "bh", "ch", "dh") else ""))
        elif o.type == x86.X86_OP_IMM:
            kinds.append("i")
        else:
            kinds.append(("gs%d" if o.mem.segment else "m%d") % (o.size * 8))
    return ins.mnemonic, tuple(kinds)


def shape_of(ins):
    """The rest of what can change the emitted code: which registers repeat, the memory operand's parts, and special
    immediates. Samples of one form are taken from different shapes first."""
    from capstone import x86
    regs, out = {}, []
    for o in ins.operands:
        if o.type == x86.X86_OP_REG:
            out.append(regs.setdefault(o.reg, len(regs)))
        elif o.type == x86.X86_OP_MEM:
            m = o.mem
            rip = m.base and ins.reg_name(m.base) == "rip"
            out.append(("rip" if rip else bool(m.base), bool(m.index), m.disp < 0))
        else:
            out.append("neg" if o.imm < 0 else min(o.imm, 2))
    return tuple(out)


def scan(image, vas):
    """[[function VA, address, count], ...]: one instruction per distinct (mnemonic, operand text with its numbers blanked)
    of the functions, with its count."""
    from capstone import Cs, CS_ARCH_X86, CS_MODE_64
    md = Cs(CS_ARCH_X86, CS_MODE_64)
    pd = xlate.pdata_of(image)
    texts, number = {}, re.compile(r"0x[0-9a-f]+|\b\d+\b")
    for va in vas:
        for ins in pd.decode(md, int(va, 16)) or []:
            texts.setdefault((ins.mnemonic, number.sub("#", ins.op_str)), [va, ins.address, 0])[2] += 1
    return list(texts.values())


def cached_scan(image, vas, out_dir):
    """scan(), kept in the build tree while the image, the function list, the extents and the scan itself are unchanged."""
    st = os.stat(image)
    key = buildcache.sha(repr((st.st_size, st.st_mtime_ns, vas, buildcache.file_digest(os.path.join(HERE, "pdata.py")),
                               inspect.getsource(scan))))
    path = os.path.join(out_dir, "insn_scan.json")
    if os.path.exists(path):
        with open(path) as f:
            doc = json.load(f)
        if doc["key"] == key:
            return doc["texts"]
    texts = scan(image, vas)
    with open(path, "w") as f:
        json.dump({"key": key, "texts": texts}, f)
    return texts


def group(image, texts):
    """({form: {shape: (function VA, instruction)}}, {form: count}) of a scan's instructions, decoded in full."""
    from capstone import Cs, CS_ARCH_X86, CS_MODE_64
    md = Cs(CS_ARCH_X86, CS_MODE_64)
    md.detail = True
    samples, counts = {}, collections.Counter()
    with pes_image.Image(image) as f:
        for va, address, n in texts:
            f.seek(address - xlate.BASE)
            ins = next(md.disasm(f.read(16), address))
            if "fs:" in ins.op_str:  # Windows x64 code never uses FS: bytes behind a jump, decoded as code
                continue
            form = form_of(ins)
            counts[form] += n
            samples.setdefault(form, {}).setdefault(shape_of(ins), (va, ins))
    return samples, counts


def undefined_flags(ins):
    """The FLAGS this instruction leaves architecturally undefined (capstone's table), as a bit mask in FLAGS order."""
    from capstone import x86
    return sum(1 << i for i, f in enumerate(FLAGS) if ins.eflags & getattr(x86, "X86_EFLAGS_UNDEFINED_%s" % f))


REG_ORDER = ("rax", "rcx", "rdx", "rbx", "rsp", "rbp", "rsi", "rdi") + tuple("r%d" % i for i in range(8, 16))


def emit_case(i, image, img, ins):
    """The C++ of one instruction as xlate emits it, and its row of the harness table. None when xlate has no semantics."""
    from capstone import x86
    ops = [xlate.rip_operand(op, ins.address + ins.size) for op in xlate.split_ops(ins.op_str)]
    em = xlate.Emitter(img, "0x%X" % ins.address, set())
    body = xlate.emit_function(em, em.va, [(ins.address, ins.mnemonic.upper(), ops)], set(), {}, set())
    if any("/*UNHANDLED" in l for l in body):
        return None
    base, index, scale, disp, size, absolute, gs = -1, -1, 1, 0, 0, 0, False
    for o in ins.operands:
        if o.type == x86.X86_OP_MEM and ins.mnemonic not in ("lea", "nop"):
            name = ins.reg_name(o.mem.base) if o.mem.base else ""
            size = max(o.size, 16)
            if o.mem.segment:  # the harness's own GS block; a base register is set to an offset inside it
                size, gs = 0, True
                base, disp = (REG_ORDER.index(name) if name else -1), o.mem.disp
            elif name == "rip":
                absolute = ins.address + ins.size + o.mem.disp
            elif not name and not o.mem.index:
                absolute = o.mem.disp & (2 ** 64 - 1)
            else:
                base = REG_ORDER.index(name) if name else -1
                index = REG_ORDER.index(ins.reg_name(o.mem.index)) if o.mem.index else -1
                scale, disp = o.mem.scale, o.mem.disp
    plain = ins.mnemonic.split()[-1]
    kind = 2 if re.match(r"^(rep\w* )?(stos|movs|lods|scas|cmps)[bwdq]$", ins.mnemonic) and not any(
        ins.reg_name(o.reg).startswith("xmm") for o in ins.operands if o.type == x86.X86_OP_REG) else 1 if plain in SHIFTS else 0
    if kind == 2:
        size = 0
    if gs:
        kind = 3
    width = ins.operands[0].size * 8 if ins.operands else 0
    count = next((o.imm for o in reversed(ins.operands) if o.type == x86.X86_OP_IMM), -1) if kind == 1 else 0
    if kind == 1 and len(ins.operands) == 1:
        count = 1
    code = "namespace c%d {\n%s\nstatic void run(PesState& s) {\n  %s\n}\n}\n" % (
        i, "\n".join(xlate.const_decls(em) + xlate.ro_decls(em)), "\n  ".join(body))
    form, kinds = form_of(ins)
    row = '  {0x%XULL, %d, c%d::run, "%s %s", "%s %s", %d, %d, %d, %dLL, %d, 0x%XULL, %d, %d, %d, %d},' % (
        ins.address, ins.size, i, form, ",".join(kinds), ins.mnemonic, ins.op_str, base, index, scale, disp, size, absolute,
        undefined_flags(ins), kind, width, count)
    return code, row


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--image", required=True)
    ap.add_argument("--out-dir", required=True)
    ap.add_argument("--samples", type=int, default=4, help="encodings per form, from different operand shapes first")
    ap.add_argument("--trials", type=int, default=400, help="states per encoding")
    ap.add_argument("--only", nargs="*", default=[])
    ap.add_argument("--cxx", default="g++")
    args = ap.parse_args()
    os.makedirs(args.out_dir, exist_ok=True)
    samples, counts = group(args.image, cached_scan(args.image, layer_vas() + EXTRA_VAS, args.out_dir))
    img = xlate.Image(args.image)
    skipped, missing, codes, table = collections.Counter(), {}, [], []
    stops = collections.Counter()
    for form in sorted(samples, key=lambda f: (f[0], f[1])):
        if NOT_COMPARED.match(form[0].split()[-1]):
            skipped[form[0]] += counts[form]
            continue
        if args.only and form[0] not in args.only:
            continue
        if (form[0], len(form[1])) in LEFT_AS_STOPS:
            stops[form[0], len(form[1])] += counts[form]
            continue
        for _, (va, ins) in sorted(samples[form].items(), key=lambda x: repr(x[0]))[:args.samples]:
            try:
                case, why = emit_case(len(table), args.image, img, ins), ""
            except Exception as e:  # noqa: BLE001 - the translator has no semantics for the form: reported, not raised
                case, why = None, " (%r)" % e
            if case is None:
                missing[form] = (counts[form], "%s %s at %#x in %s%s" % (ins.mnemonic, ins.op_str, ins.address, va, why))
                continue
            codes.append(case[0])
            table.append(case[1])
    cases_h = os.path.join(args.out_dir, "insn_cases.inc")
    with open(cases_h, "w") as f:
        f.write("\n".join(codes) + "\nstatic const Case kCases[] = {\n" + "\n".join(table) + "\n};\n")
    exe = os.path.join(args.out_dir, "insn_check")
    subprocess.run([args.cxx, "-std=c++20", "-O1", "-w", "-I", driver.TRANSLATED_DIR, "-I", args.out_dir, "-o", exe, MAIN_CPP], check=True)
    with tempfile.NamedTemporaryFile(dir=args.out_dir) as laid:  # the check maps the program as it lies in memory
        with pes_image.Image(args.image) as f:
            shutil.copyfileobj(f, laid)
        laid.flush()
        ran = subprocess.run([exe, laid.name, str(args.trials)], capture_output=True, text=True)
    print(ran.stdout, end="")
    if ran.stderr:
        print(ran.stderr[-2000:], file=sys.stderr)
    print("forms: %d in %d in-scope instructions; %d encodings compared; not implemented: %d; control flow and system, not compared: %s"
          % (len(samples), sum(counts.values()), len(table), len(missing), ", ".join("%s %d" % x for x in skipped.most_common(40))))
    for key, n in stops.items():
        print("left as a stop: %s with %d operands, %d uses: %s" % (*key, n, LEFT_AS_STOPS[key]))
    for (m, kinds), (n, where) in sorted(missing.items(), key=lambda x: -x[1][0]):
        print("NOT IMPLEMENTED %s %s: %d uses, e.g. %s" % (m, ",".join(kinds), n, where))
    return 1 if ran.returncode or missing else 0


if __name__ == "__main__":
    sys.exit(main())
