"""data_targets.py: the functions a function reaches through a pointer table in the image's data, which no call names. grow_layer.py adds them to
the layer's list with the function."""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import driver  # noqa: E402
import gen_dispatch  # noqa: E402
import xlate  # noqa: E402

NATIVE_VAS = frozenset(gen_dispatch.natives())  # GF-native implementations the dispatch table sends these addresses to: never translated

NEVER_TRANSLATED = frozenset(driver.MODEL_MAP) | NATIVE_VAS  # answered by a model or by GF's own service

def pointer_run(img, entries, at, jump_table=0):
    """The functions in the run of code pointers that starts at `at`; of a jump table of jump_table entries, every
    address, labels inside a body included.
    ponytail: a table with other fields between its pointers is read to the first of them."""
    out = set()
    end = at + 8 * jump_table if jump_table else xlate.COMPUTED_RET_RANGES[0][0]
    while driver.CODE_HI <= at <= end - 8 and at % 8 == 0:
        entry = int.from_bytes(img.read(at, 8), "little")
        if not driver.CODE_LO <= entry < driver.CODE_HI:
            break
        if jump_table or entries.is_boundary(entry):
            out.add(entry)
        at += 8
    return out

def guard_count(lines, k):
    """The table entries the `cmp idx, N; ja` before lines[k] admits; 0 without one. Adjacent jump tables form one run of
    pointers, so only a guard says where this one ends."""
    for i in range(k - 2, max(k - 7, -1), -1):
        _, mnemonic, ops = lines[i]
        if mnemonic == "CMP" and len(ops) == 2 and lines[i + 1][1] == "JA" and xlate.is_imm(ops[1]):
            return xlate.imm_val(ops[1]) + 1
    return 0

# A rip-relative operand, or one with an image-relative displacement (`[r10 + rax*8 + 0x3449db0]`, r10 the image's base).
RIP_OPERAND = re.compile(r"\[rip ([+-]) (0x[0-9a-f]+)\]")

FAR_DISPLACEMENT = re.compile(r"\+ (0x[0-9a-f]{7,})\]")

def data_targets(image, va):
    """What the initialised data tables va's code references hold: at a rip-relative address of a writable section
    (read-only ones are taken_functions'), or at an image-relative displacement of any data section. A table jumped
    through holds labels too; any other holds functions.
    ponytail: each label is a whole copy of its body; a `switch` in xlate for 64-bit tables would drop the own-body ones."""
    import capstone
    img, entries, out = xlate.Image(image), xlate.pdata_of(image), set()
    lines = xlate.capstone_decode(image, va)
    for k, (address, mnemonic, ops) in enumerate(lines):
        for op in ops:
            if "[" not in op:
                continue
            rip = RIP_OPERAND.search(op)
            if rip:
                size = lines[k + 1][0] - address if k + 1 < len(lines) else 0
                if not 0 < size <= xlate.MAX_INSN_BYTES:  # the last instruction before a gap
                    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
                    size = next(md.disasm(img.read(address, xlate.MAX_INSN_BYTES), address)).size
                at = address + size + (-1 if rip[1] == "-" else 1) * int(rip[2], 16)
                if not (driver.CODE_HI <= at < xlate.COMPUTED_RET_RANGES[0][0] and img.writable(at)):
                    continue
            else:
                far = FAR_DISPLACEMENT.search(op)
                if not far:
                    continue
                at = xlate.BASE + int(far[1], 16)
            out |= pointer_run(img, entries, at, guard_count(lines, k) if mnemonic == "JMP" else 0)
    return out
