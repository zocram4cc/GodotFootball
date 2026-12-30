#!/usr/bin/env python3
"""translate.py: PES function (asm + image bytes) -> C++ (build tree only).

One integrated, deterministic translator. Reads the user's unpacked image
(PES_IMAGE, file offset = VA - 0x140000000) for every constant; bakes them
as VA-cited constexpr. Never commits PES bytes (only VAs + offsets in tools).

Bytes beat the decompile: signedness from Jcc/CMOVcc/SETcc opcodes, float
polarity from COMISS vs UCOMISS + JP presence, CMOV (not branches).

Memory model (mirrors run.py): flat PesMem with baked image runs + caller
regions + stack segment. RSP is a plain u64 (PUSH/POP/CALL adjust it).
CALL intra-set = C++ sibling call with RSP push/pop. Tail JMP = sibling
call + return. Switch (LEA [0x140000000] + table + ADD + JMP reg) = baked
table + switch statement. Deterministic: sorted labels/tables, %a floats.

Usage: translate.py --image IMG --asm FILE --va 0xVA --out OUT.cpp
         [--pilot VA ...] [--header OUT.h]
"""
import json
import argparse
import functools
import os
import re
import struct
import threading
import sys
import flow
import regsets
import pdata
import stubs as stub_table
sys.path.append(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../pes21_import"))
import pes_image  # noqa: E402

NATIVE_TARGETS = frozenset("0x%X" % v for v in stub_table.natives())

BASE = 0x140000000

GPR = {"rax": 0, "rcx": 1, "rdx": 2, "rbx": 3, "rsp": 4, "rbp": 5,
       "rsi": 6, "rdi": 7, "r8": 8, "r9": 9, "r10": 10, "r11": 11,
       "r12": 12, "r13": 13, "r14": 14, "r15": 15}
SUB = {"eax": ("rax", 32, 0), "ebx": ("rbx", 32, 0), "ecx": ("rcx", 32, 0),
       "edx": ("rdx", 32, 0), "esi": ("rsi", 32, 0), "edi": ("rdi", 32, 0),
       "ebp": ("rbp", 32, 0), "esp": ("rsp", 32, 0),
       "r8d": ("r8", 32, 0), "r9d": ("r9", 32, 0), "r10d": ("r10", 32, 0),
       "r11d": ("r11", 32, 0), "r12d": ("r12", 32, 0), "r13d": ("r13", 32, 0),
       "r14d": ("r14", 32, 0), "r15d": ("r15", 32, 0),
       "ax": ("rax", 16, 0), "bx": ("rbx", 16, 0), "cx": ("rcx", 16, 0),
       "dx": ("rdx", 16, 0), "si": ("rsi", 16, 0), "di": ("rdi", 16, 0),
       "bp": ("rbp", 16, 0), "sp": ("rsp", 16, 0),
       "r8w": ("r8", 16, 0), "r9w": ("r9", 16, 0),
       "r10w": ("r10", 16, 0), "r11w": ("r11", 16, 0),
       "r12w": ("r12", 16, 0), "r13w": ("r13", 16, 0),
       "r14w": ("r14", 16, 0), "r15w": ("r15", 16, 0),
       "al": ("rax", 8, 0), "bl": ("rbx", 8, 0), "cl": ("rcx", 8, 0),
       "dl": ("rdx", 8, 0), "sil": ("rsi", 8, 0), "dil": ("rdi", 8, 0),
       "bpl": ("rbp", 8, 0), "spl": ("rsp", 8, 0),
       "r8b": ("r8", 8, 0), "r9b": ("r9", 8, 0), "r10b": ("r10", 8, 0),
       "r11b": ("r11", 8, 0), "r12b": ("r12", 8, 0), "r13b": ("r13", 8, 0),
       "r14b": ("r14", 8, 0), "r15b": ("r15", 8, 0),
       "ah": ("rax", 8, 8), "bh": ("rbx", 8, 8),
       "ch": ("rcx", 8, 8), "dh": ("rdx", 8, 8)}
REGSET = set(GPR) | set(SUB) | {"xmm%d" % i for i in range(16)}
PARENT = dict(GPR)
for _r in REGSET:
    if _r in GPR:
        PARENT[_r] = _r
    elif _r in SUB:
        PARENT[_r] = SUB[_r][0]
    else:
        PARENT[_r] = _r

# The packer's section of relocated and obfuscated code (.impdata: 0x143D14000 up to .reloc at 0x15B952000, the image's section table): its `ret`
# may be a computed jump (emit_branch). A list so a test can name its synthetic function's range.
COMPUTED_RET_RANGES = [(0x143D14000, 0x15B952000)]
MAX_INSN_BYTES = 15  # the x86 limit
CODE_BYTES = 0x252E800  # PES's plain code, from BASE (driver.CODE_HI)

CCMAP = {
    "JZ": "z", "JE": "z", "JNZ": "nz", "JNE": "nz",
    "JC": "c", "JB": "c", "JNAE": "c", "JNC": "nc", "JAE": "nc",
    "JNB": "nc", "JA": "a", "JNBE": "a", "JBE": "be", "JNA": "be",
    "JL": "l", "JNGE": "l", "JGE": "ge", "JNL": "ge",
    "JLE": "le", "JNG": "le", "JG": "g", "JNLE": "g",
    "JS": "s", "JNS": "ns", "JP": "p", "JPE": "p",
    "JNP": "np", "JPO": "np", "JO": "o", "JNO": "no",
}


FLAG_BIT = {"cf": 1, "zf": 2, "sf": 4, "of": 8, "pf": 16}
ALL_FLAGS = 31
CC_FLAGS = {"z": 2, "nz": 2, "c": 1, "nc": 1, "a": 3, "be": 3, "l": 12, "ge": 12, "le": 14, "g": 14, "s": 4, "ns": 4, "p": 16, "np": 16,
            "o": 8, "no": 8}  # the flags each condition reads, as FLAG_BIT masks

# SSE instructions `op xmm, xmm/mem[, imm]` whose result is the instruction's own (emit_sse), and those that answer in a general register.
SSE_OPS = frozenset("""
    ADDPS ADDPD ADDSS ADDSD SUBPS SUBPD SUBSS SUBSD MULPS MULPD MULSS MULSD DIVPS DIVPD DIVSS DIVSD MINPS MINPD MINSS MINSD MAXPS MAXPD
    MAXSS MAXSD SQRTPS SQRTPD SQRTSS SQRTSD RCPPS RCPSS RSQRTPS RSQRTSS HADDPS HADDPD UNPCKLPS UNPCKHPS UNPCKLPD UNPCKHPD SHUFPS SHUFPD
    PSHUFD PSHUFLW PSHUFHW PSHUFB PUNPCKLBW PUNPCKLWD PUNPCKLDQ PUNPCKLQDQ PUNPCKHBW PUNPCKHWD PUNPCKHDQ PUNPCKHQDQ PACKSSWB PACKSSDW
    PACKUSWB PACKUSDW PADDB PADDW PADDD PADDQ PSUBB PSUBW PSUBD PSUBQ PMULLW PMULHW PMULHUW PMULLD PMULUDQ PMULDQ PMADDWD PCMPEQB PCMPEQW
    PCMPEQD PCMPGTB PCMPGTW PCMPGTD PMINUB PMAXUB PMINSW PMAXSW PMINSD PMAXSD PMINUD PMAXUD PAVGB PAVGW PSADBW PSLLW PSLLD PSLLQ PSRLW
    PSRLD PSRLQ PSRAW PSRAD PSLLDQ PSRLDQ PALIGNR PMOVSXBW PMOVSXBD PMOVSXWD PMOVSXDQ PMOVZXBW PMOVZXBD PMOVZXWD PMOVZXDQ MOVHLPS MOVLHPS
    MOVSHDUP MOVSLDUP MOVDDUP CVTPS2PD CVTPD2PS CVTDQ2PS CVTDQ2PD CVTPS2DQ CVTTPS2DQ CVTPD2DQ CVTTPD2DQ CVTSS2SD CVTSD2SS PINSRW ROUNDSS
    ROUNDSD ROUNDPS ROUNDPD""".split())
SSE_COMPARE = re.compile(r"^CMP(EQ|LT|LE|UNORD|NEQ|NLT|NLE|ORD)(PS|PD|SS|SD)$")
SSE_TO_GPR = frozenset("CVTSS2SI CVTTSS2SI CVTSD2SI CVTTSD2SI MOVMSKPS MOVMSKPD PMOVMSKB PEXTRW".split())
SSE_BITWISE = frozenset("ANDPS ANDPD PAND ORPS ORPD POR XORPS XORPD PXOR ANDNPS ANDNPD PANDN".split())
SSE_MOVES = frozenset("""MOVSS MOVSD MOVD MOVQ MOVAPS MOVUPS MOVAPD MOVUPD MOVDQA MOVDQU MOVHPS MOVHPD MOVLPS MOVLPD
    COMISS UCOMISS COMISD UCOMISD CVTSI2SS CVTSI2SD""".split())


def is_packed(va):
    return any(lo <= va < hi for lo, hi in COMPUTED_RET_RANGES)


def cc_of(mnem):
    m = mnem.upper()
    if m.startswith("J"):
        return CCMAP.get(m)
    if m.startswith("CMOV"):
        return CCMAP.get("J" + m[4:])
    if m.startswith("SET"):
        return CCMAP.get("J" + m[3:])
    return None


def imm_val(s):
    s = s.strip().lower()
    if s.startswith("-0x"):
        return -int(s[1:], 16)
    if s.startswith("0x"):
        return int(s, 16)
    return int(s, 0)


def is_imm(s):
    try:
        imm_val(s)
        return True
    except (ValueError, AttributeError):
        return False

@functools.lru_cache(None)
def written_at_run_time():
    """(address, bytes) of image_hashes.json's masks."""
    with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../pes21_import/image_hashes.json")) as f:
        return [(int(va, 16), size) for section in json.load(f)["sections"].values() for va, size in section.get("mask", ())]


class Image:
    """Byte source: the program as in memory (pes_image.py). Records every read VA."""
    def __init__(self, path):
        self.path = path
        self.f = pes_image.Image(path)
        self.size = self.f.size
        self._secs = None

    def read(self, va, n):
        off = va - BASE
        if off < 0 or off + n > self.size:
            raise SystemExit("xlate: image unreadable at %#x" % va)
        self.f.seek(off)
        blob = self.f.read(n)
        if len(blob) != n:
            raise SystemExit("xlate: image unreadable at %#x" % va)
        return blob

    def writable(self, va):
        """True if the VA lives in a writable image section (.data etc), or is one of the places image_hashes.json masks: there the
        running program writes into a read-only section (the addresses of Windows' functions, above all), so PES2021.exe and a dump of the
        running game hold different words, and neither's is the one the program reads later.

        Reads the section table from the image itself (no bridge). The
        unpacked dump keeps the packed layout's section table, so VAs
        map the same way. Unknown VA -> writable (safe: live memory
        read, never a stale baked constant). `.impdata` (rwx, the protector's section) is constant outside the
        measured IMPDATA_VOLATILE_RVA pages (full_snapshot.py): its xor-masked constants (`mov eax,[w]; xor eax,K`) are
        the image's words in every capture, so they bake like read-only data; a volatile page stays a live read.
        """
        if self._secs is None:
            self._secs = []
            try:
                self.f.seek(0x3C)
                pe = int.from_bytes(self.f.read(4), "little")
                self.f.seek(pe + 6)
                nsec = int.from_bytes(self.f.read(2), "little")
                self.f.seek(pe + 20)
                ohsize = int.from_bytes(self.f.read(2), "little")
                self.f.seek(pe + 24 + 24)
                base = int.from_bytes(self.f.read(8), "little")
                self.f.seek(pe + 24 + ohsize)
                for _ in range(min(nsec, 64)):
                    raw = self.f.read(40)
                    if len(raw) < 40:
                        break
                    vsize, rva = int.from_bytes(raw[8:12], "little"), \
                        int.from_bytes(raw[12:16], "little")
                    rsize = int.from_bytes(raw[16:20], "little")
                    flags = int.from_bytes(raw[36:40], "little")
                    size = max(vsize, rsize)
                    if size and rsize:
                        self._secs.append((base + rva, size, bool(flags & 0x80000000),
                                           raw[:8].rstrip(b"\0") == b".impdata"))
            except OSError:
                pass
        from full_snapshot import IMPDATA_VOLATILE_RVA
        if any(at <= va < at + size for at, size in written_at_run_time()):
            return True
        for sva, ssize, wr, imp in self._secs:
            if sva <= va < sva + ssize:
                return wr and not (imp and (va - BASE) & ~0xFFF not in IMPDATA_VOLATILE_RVA)
        return True


def reg_parent(name):
    n = name.lower()
    if n in GPR:
        return GPR[n], 64, 0
    p, bits, sh = SUB[n]
    return GPR[p], bits, sh


def reg_read(name):
    """C u64 expression reading an integer register."""
    i, bits, sh = reg_parent(name)
    if bits == 64:
        return "s.gpr[%d]" % i
    if bits == 32:
        return "((uint64_t)(uint32_t)s.gpr[%d])" % i
    if bits == 16:
        return "((uint64_t)(uint16_t)s.gpr[%d])" % i
    return "((uint64_t)(uint8_t)(s.gpr[%d] >> %d))" % (i, sh)


def reg_write(name, expr):
    """C statement writing an integer register (x86 width discipline)."""
    i, bits, sh = reg_parent(name)
    if bits == 64:
        return "s.gpr[%d] = (uint64_t)(%s);" % (i, expr)
    if bits == 32:
        # 32-bit writes zero-extend.
        return "s.gpr[%d] = (uint64_t)(uint32_t)(%s);" % (i, expr)
    if bits == 16:
        return ("s.gpr[%d] = (s.gpr[%d] & 0xFFFFFFFFFFFF0000ULL) | "
                "((uint64_t)(uint16_t)(%s));") % (i, i, expr)
    if sh:
        return ("s.gpr[%d] = (s.gpr[%d] & ~(0xFFULL << %d)) | "
                "(((uint64_t)(uint8_t)(%s)) << %d);") % (i, i, sh, expr, sh)
    return ("s.gpr[%d] = (s.gpr[%d] & 0xFFFFFFFFFFFFFF00ULL) | "
            "((uint64_t)(uint8_t)(%s));") % (i, i, expr)


def sext(expr, bits):
    sh = 64 - bits
    # Cast to int64 BEFORE the right shift: the >> must be arithmetic.
    # ((int64_t)(bits << sh) >> sh) sign-extends; the old order shifted
    # the unsigned value (logical) and cast after, which zero-extends.
    return "(((int64_t)(((uint64_t)(%s) << %d))) >> %d)" % (expr, sh, sh)


def find_guards(lines):
    """(cmp index, index register parent, bound, jcc index, jcc, target) for
    each CMP reg, imm directly followed by a Jcc to a VA in the body."""
    out = []
    for i in range(len(lines) - 1):
        _, m, ops = lines[i]
        if m != "CMP" or len(ops) != 2 or not is_imm(ops[1]):
            continue
        _, m2, ops2 = lines[i + 1]
        if not m2.startswith("J") or cc_of(m2) is None or not is_imm(ops2[0]):
            continue
        out.append((i, PARENT.get(ops[0].strip().lower()), imm_val(ops[1]),
                    i + 1, m2.upper(), imm_val(ops2[0])))
    return out


# Signed conditional jumps: a guard that uses one bounds the index from above only (a negative index passes it), so no
# window that starts at the table base may be baked from it (1426484F0's anime class table: CMP 0x5E; JL admits -0x80..-1).
SIGNED_JCC = {"JL", "JNGE", "JLE", "JNG", "JG", "JNLE", "JGE", "JNL"}


def _bounded_by_copy(em, p, ia):
    """How many index values (0..n-1) the guard before access ia admits for
    index register parent p, or None when no guard governs the access."""
    lines = em.lines
    k = ia - 1
    while k >= 0 and not (lines[k][2] and
                          PARENT.get(lines[k][2][0].strip().lower()) == p):
        k -= 1
    if k < 0 or lines[k][1] not in ("MOVSXD", "MOVZX", "MOV") or \
            len(lines[k][2]) != 2:
        return None
    src = PARENT.get(lines[k][2][1].strip().lower())
    acc = lines[ia][0]
    count = None
    for _, greg, bound, ji, mn, tgt in em.guards:
        if mn in SIGNED_JCC:  # a signed guard bounds the index from above only: the window needs its lower bound (ro_tables)
            continue
        if greg != src or ji >= k:
            continue
        if any(lines[x][2] and
               PARENT.get(lines[x][2][0].strip().lower()) == src
               for x in range(ji + 1, k)):
            continue
        if lines[ji][0] < acc < tgt:  # access on the fall-through path
            if any(lines[x][0] in em.labels for x in range(ji + 1, ia + 1)):
                continue
            if mn in ("JA", "JNBE", "JG", "JNLE"):
                count = bound + 1
            elif mn in ("JAE", "JNB", "JGE", "JNL"):
                count = bound
        elif acc >= tgt:  # access on the taken path
            if any(lines[x][0] in em.labels and lines[x][0] > tgt
                   for x in range(ji + 1, ia + 1)):
                continue
            if mn in ("JB", "JNAE", "JL", "JNGE"):
                count = bound
            elif mn in ("JBE", "JNA", "JLE", "JNG"):
                count = bound + 1
    return count


def _bounded_by_self(em, p, ia):
    """The count the index register p is guarded to before access ia when the guard compares p itself (`cmp r8, 0x1f ; ja`)
    and nothing writes p between the guard and the access: bound + 1 on the fall-through of a JA (1403AE220: the table
    `[rax + r8*4 - 0xc]` after `cmp r8, 0x1f ; ja`). None otherwise."""
    lines = em.lines
    acc = lines[ia][0]
    count = None
    for _, greg, bound, ji, mn, tgt in em.guards:
        if mn in SIGNED_JCC:  # signed: no lower bound (see _bounded_by_copy)
            continue
        if greg != p or ji >= ia or not (lines[ji][0] < acc < tgt):
            continue
        if any(lines[x][2] and PARENT.get(lines[x][2][0].strip().lower()) == p and lines[x][1] not in ("CMP", "TEST")
               for x in range(ji + 1, ia)):
            continue
        if any(lines[x][0] in em.labels for x in range(ji + 1, ia + 1)):
            continue
        if mn in ("JA", "JNBE", "JG", "JNLE"):
            count = bound + 1
    return count


def bounded_index(em, p, ia):
    """How many index values (0..n-1) the guard before access ia admits for index register parent p, or None: a guard on
    the register a MOV copied from (_bounded_by_copy), else a guard on p itself (_bounded_by_self)."""
    count = _bounded_by_copy(em, p, ia)
    return count if count is not None else _bounded_by_self(em, p, ia)


# Instructions that write registers their operand list does not name; a CALL clobbers the caller-saved set.
IMPLICIT_WRITERS = {"MUL", "DIV", "IDIV", "CDQ", "CQO", "CWD", "CDQE", "CBW", "CWDE", "CPUID", "RDTSC", "RDTSCP", "LEAVE", "MOVSB",
                    "MOVSW", "MOVSD", "MOVSQ", "STOSB", "STOSW", "STOSD", "STOSQ", "LODSB", "LODSW", "LODSD", "LODSQ",
                    "SCASB", "SCASW", "SCASD", "SCASQ", "CMPSB", "CMPSW", "CMPSQ", "SYSCALL"}
NO_REG_WRITE = {"CMP", "TEST", "PUSH", "UCOMISS", "COMISS", "UCOMISD", "COMISD", "BT", "NOP", "RET"}
CALLER_SAVED = ("rax", "rcx", "rdx", "r8", "r9", "r10", "r11")


def written(m, ops):
    """The register parents instruction (m, ops) may write."""
    if m == "CALL":
        return CALLER_SAVED
    if m in IMPLICIT_WRITERS or (m == "IMUL" and len(ops) == 1):
        return ("rax", "rcx", "rdx", "rsi", "rdi")
    if not ops or m in NO_REG_WRITE or m.startswith("J"):
        return ()
    dests = [ops[0]] + (ops[1:2] if m in ("XCHG", "XADD") else [])
    return tuple(r for r in (PARENT.get(o.strip().lower()) for o in dests) if r in GPR) + \
        (("rax",) if m == "CMPXCHG" else ())


def reaching_defs(lines, jmpreg):
    """before[i]: register parent -> frozenset of the instruction indices whose write may reach instruction i (a
    register missing from the map holds a value from outside the function). Forward may-analysis over the CFG."""
    at = {a: i for i, (a, _, _) in enumerate(lines)}
    before = [None] * len(lines)
    before[0] = {}
    work = [0]
    while work:
        i = work.pop()
        a, m, ops = lines[i]
        out = dict(before[i])
        for r in written(m, ops):
            out[r] = frozenset([i])
        succ = []
        info = jmpreg.get(a)
        if m == "JMP":
            if info and info.get("words"):
                succ = [info["base"] + w for w in info["words"]]
            elif info and info.get("own"):
                succ = info["own"]
            elif ops and is_imm(ops[0]):
                succ = [imm_val(ops[0])]
        elif m != "RET":
            succ = [lines[i + 1][0]] if i + 1 < len(lines) else []
            if m.startswith("J") and ops and is_imm(ops[0]):
                succ.append(imm_val(ops[0]))
        for t in succ:
            j = at.get(t)
            if j is None:
                continue
            old = before[j]
            outside = frozenset([-1])  # a path on which the register was never written here
            new = out if old is None else {r: old.get(r, outside) | out.get(r, outside) for r in set(old) | set(out)}
            if new != old:
                before[j] = new
                work.append(j)
    return before


def flag_use(m, ops):
    """(read, killed) FLAG_BIT masks of one instruction. A flag it may leave as it was (a shift or rotate by CL, whose count can be
    zero) or leaves undefined is not killed: the earlier value stays live through it."""
    if m.startswith("LOCK "):
        m = m[5:]
    if m in ("ADD", "SUB", "CMP", "TEST", "AND", "OR", "XOR", "NEG", "XADD", "CMPXCHG", "COMISS", "UCOMISS", "COMISD", "UCOMISD", "POPFQ"):
        return 0, ALL_FLAGS
    if m in ("ADC", "SBB"):
        return FLAG_BIT["cf"], ALL_FLAGS
    if m in ("INC", "DEC"):
        return 0, ALL_FLAGS & ~FLAG_BIT["cf"]
    if m in ("SHL", "SHR", "SAR"):
        fixed = len(ops) == 1 or (is_imm(ops[1]) and imm_val(ops[1]) & 31)
        return 0, ALL_FLAGS if fixed else 0
    if m in ("IMUL", "MUL"):
        return 0, FLAG_BIT["cf"] | FLAG_BIT["of"]
    if m in ("STC", "CLC", "BT", "BTC", "BTR", "BTS"):
        return 0, FLAG_BIT["cf"]
    if m in ("RCL", "RCR", "CMC"):
        return FLAG_BIT["cf"], 0
    if m == "PUSHFQ":
        return ALL_FLAGS, 0
    cc = cc_of(m)
    return (CC_FLAGS[cc] if cc else 0), 0


def live_flags(lines, jmpreg, at_exit=0):
    """Per instruction, the flags some path after it reads before writing them again (a backward may-analysis over the CFG).
    at_exit: the flags live where control leaves the function. The ABI passes none; the packer's code is not bound by it."""
    at = {a: i for i, (a, _, _) in enumerate(lines)}
    succ, use = [], []
    for i, (a, m, ops) in enumerate(lines):
        info, out, leaves = jmpreg.get(a), [], False
        if m == "JMP":
            if info and info.get("words"):
                out = [info["base"] + w for w in info["words"]] + [info["default"]]
            elif info and info.get("own"):
                out = info["own"] + [None]
            else:
                out = [imm_val(ops[0])] if ops and is_imm(ops[0]) else [None]
        elif m == "RET":
            out = [None]
        else:
            out = [lines[i + 1][0]] if i + 1 < len(lines) else [None]
            if (m.startswith("J") or m == "LOOP") and ops and is_imm(ops[0]):
                out.append(imm_val(ops[0]))
        leaves = any(t not in at for t in out)
        exits = ALL_FLAGS if a >= FALL_LINE else at_exit  # the rest of a split function reads the flags its first part left
        succ.append((tuple(at[t] for t in out if t in at), exits if leaves else 0))
        use.append(flag_use(m, ops))
    before = [0] * len(lines)
    after = [0] * len(lines)
    changed = True
    while changed:
        changed = False
        for i in range(len(lines) - 1, -1, -1):
            live = succ[i][1]
            for j in succ[i][0]:
                live |= before[j]
            after[i] = live
            new = use[i][0] | (live & ~use[i][1])
            if new != before[i]:
                before[i] = new
                changed = True
    return after


def image_value(em, d):
    """The image VA instruction d loads into its 64-bit register: a LEA of an image VA, or a MOV of a pointer stored in a
    read-only image slot. None for any other write."""
    if d < 0:
        return None
    _, m, ops = em.lines[d]
    if m not in ("LEA", "MOV") or len(ops) != 2 or "[" not in ops[1] or ops[0].strip().lower() not in GPR:
        return None
    mp = parse_mem(ops[1][ops[1].find("[") + 1:ops[1].rfind("]")])
    if not mp or mp["absolute"] is None or mp["base"] is not None or mp["index"] is not None or mp.get("seg"):
        return None
    va = mp["absolute"]
    if m == "LEA":
        return va if BASE <= va < BASE + em.img.size else None
    if BASE <= va and va + 8 <= BASE + em.img.size and not em.img.writable(va):
        p = struct.unpack("<Q", em.img.read(va, 8))[0]
        return p if BASE <= p < BASE + em.img.size else None
    return None


def reg_defs(em, breg, ia):
    return em.defs[ia].get(breg, frozenset()) if em.defs[ia] else frozenset()


def image_pointer(em, breg, ia):
    """The image VA register parent breg holds before instruction ia when every definition reaching it loads the same one
    (image_value); None otherwise."""
    vals = {image_value(em, d) for d in reg_defs(em, breg, ia)}
    return vals.pop() if len(vals) == 1 and None not in vals else None


# The origin set's poison element: a conditional move chooses between an image table and a value no image holds (a caller's pointer).
# Such a base is an ordinary memory read: the window and the bake apply only when every candidate is an image table.
MIXED = "mixed"
# The other poison: a runtime address less an image address (140388EA0: `sub r8, r12`, r12 = "true"). What is added back to it is the runtime
# address again, so no image table is read.
DIFFERENCE = "difference"


def image_origins(em, breg, ia, seen=None):
    """The image VAs register parent breg before instruction ia may be derived from: image_value defs, followed through
    pointer arithmetic, register copies and LEAs (with the LEA's displacement: `lea r10, [rsi + 4]` of 0x140752A40; a loop-walked
    pointer, a LEA of its own register, keeps its origin). MIXED is added when a conditional
    move's candidates are image-derived and runtime-derived alike (the caller must not window or bake that base)."""
    seen = set() if seen is None else seen
    out = set()
    for d in reg_defs(em, breg, ia):
        if (breg, d) in seen:
            continue
        seen.add((breg, d))
        v = image_value(em, d)
        if v is not None:
            out.add(v)
            continue
        if d < 0:
            continue
        _, m, ops = em.lines[d]
        if not ops or ops[0].strip().lower() not in GPR:
            continue
        if m.startswith("CMOV") and len(ops) == 2:
            # A conditional move keeps the destination's old value or takes the source (the loop base of 0x1406B9B20 is
            # `cmove r11, rax` between two image tables). Each candidate is followed on its own, with its own copy of seen.
            cands = []
            for r in ops[0:2]:
                p = PARENT.get(r.strip().lower())
                cands.append(image_origins(em, p, d, set(seen)) if p in GPR else set())
            if any(cands) and not all(cands):
                out.add(MIXED)
            for c in cands:
                out |= c
            continue
        disp = 0
        if m == "SUB" and PARENT.get(ops[1].strip().lower()) in GPR:
            less = image_origins(em, PARENT[ops[1].strip().lower()], d, set(seen))
            if less and MIXED not in less:
                if not image_origins(em, PARENT[ops[0].strip().lower()], d, set(seen)):
                    out.add(DIFFERENCE)
                continue  # two image addresses: their distance, an integer
        if m in ("ADD", "SUB", "INC", "DEC", "AND"):
            regs = [ops[0]] + (ops[1:2] if m == "ADD" else [])
        elif m == "MOV":
            regs = ops[1:2]
        elif m == "LEA" and len(ops) == 2 and "[" in ops[1]:
            mp = parse_mem(ops[1][ops[1].find("[") + 1:ops[1].rfind("]")])
            regs = [r for r in (mp["base"], mp["index"]) if r] if mp else []
            if mp and breg not in {PARENT.get(r, r) for r in regs}:
                disp = mp["disp"]
        else:
            continue
        for r in regs:
            p = PARENT.get(r.strip().lower())
            if p in GPR:
                out |= {o if o in (MIXED, DIFFERENCE) else o + disp for o in image_origins(em, p, d, seen)}
    return out


def parse_mem(inner):
    # Split on + and - (but not on a leading sign or 0x digits). "rdi - 8"
    # -> ["rdi", "-8"]; "rcx+rax*4-0x10" works the same. A segment prefix ("gs:0x58", from "gs:[0x58]" by
    # split_ops) is the thread block's base: it is kept as seg and added to the address, never an absolute VA.
    text = inner.strip().lower()
    seg = None
    if text.startswith("gs:"):
        seg, text = "gs", text[3:]
    tmp = re.sub(r"\s*-\s*", "+-", text)
    parts = [p.strip() for p in tmp.split("+") if p.strip() != ""]
    base = None
    index = None
    scale = 1
    nums = []
    ok = True
    for p in parts:
        if p.split("*")[0] in ("riz", "eiz"):  # zero-index pseudo register (alignment padding) adds nothing
            continue
        mm = re.fullmatch(r"([a-z][a-z0-9]*)\*0x([0-9a-f]+)", p)
        if mm and mm.group(1) in REGSET:
            index, scale = mm.group(1), int(mm.group(2), 16)
            continue
        mm = re.fullmatch(r"([a-z][a-z0-9]*)\*(\d+)", p)
        if mm and mm.group(1) in REGSET:
            index, scale = mm.group(1), int(mm.group(2))
            continue
        if p in REGSET:
            if base is None:
                base = p
            elif index is None:
                index, scale = p, 1
            else:
                ok = False
            continue
        try:
            nums.append(int(p, 16) if p.startswith("0x") else int(p, 0))
            continue
        except ValueError:
            ok = False
    if not ok:
        return None
    disp = sum(nums)
    absolute = nums[0] if (base is None and index is None and nums and seg is None) else None
    return {"base": base, "index": index, "scale": scale, "disp": disp,
            "absolute": absolute, "seg": seg}

# Named import slots (import_slots.py -> import_slots.json) and their models (import_stubs.json, the contract
# the snapshot harness runs). A CALL through a slot with a model is that model's effect, as the OS export has it.
IMPORT_SLOT_OP = re.compile(r"^(?:qword\s+ptr\s+)?\[\s*(0x[0-9a-f]+)\s*\]$")
_IMPORT_TABLES = None


def _import_tables():
    global _IMPORT_TABLES
    if _IMPORT_TABLES is None:
        here = os.path.dirname(os.path.abspath(__file__))
        slots = json.load(open(os.path.join(here, "import_slots.json")))["slots"]
        models = {}
        for e in json.load(open(os.path.join(here, "import_stubs.json")))["imports"]:
            models[(e["module"].lower(), e["export"])] = e
        _IMPORT_TABLES = (slots, models)
    return _IMPORT_TABLES


def _os_arena():
    """import_stubs.json's os_arena as ints: {"base", "bytes", "block"}, the VirtualAlloc model's arena."""
    here = os.path.dirname(os.path.abspath(__file__))
    return {k: int(v, 16) for k, v in json.load(open(os.path.join(here, "import_stubs.json")))["os_arena"].items() if k != "note"}


def absolute_slot(op):
    """The slot VA of an absolute memory operand (qword ptr [0x...]), or None."""
    m = IMPORT_SLOT_OP.match(op.strip().lower())
    return int(m.group(1), 16) if m else None


def push_return(va):
    """C++ for the word a CALL pushes: the address after it. The translation returns as C++ does and never reads it, but PES's code does:
    its frames reuse the slot without clearing it (0x1409322D0 copies a struct whose padding holds half of an old one)."""
    return "s.gpr[4] -= 8; s.wr(s.gpr[4], 0x%XULL, 8);" % va


def import_model_lines(op, jump, ret=0):
    """C++ for a CALL (jump=False) or JMP (jump=True) through an absolute slot that names a modelled export, or
    None (not a named import). The model runs exactly as the harness runs it. A call pushes its return address
    (ret) and the model returns to it. A jump has no return address of its own: the
    model's ret returns to the caller, so the translated function returns after it."""
    slot_va = absolute_slot(op)
    if slot_va is None:
        return None
    slots, models = _import_tables()
    slot = slots.get("0x%X" % slot_va)
    if not slot or slot.get("kind") != "export":
        return None
    e = models.get((slot["module"].lower(), slot["export"]))
    if e is None or "do" not in e:  # no translator mirror (a harness-only code_hex model): the call stays on the dispatch path
        return None
    push_ret = "" if jump else push_return(ret)
    pop_ret = "" if jump else " s.gpr[4] += 8;"
    if e["do"] == "return":
        value = int(str(e["value"]), 0) & 0xFFFFFFFFFFFFFFFF
        return ["{ " + push_ret + " s.gpr[0] = %dULL;%s }" % (value, pop_ret)]
    if e["do"] == "wait":
        # WaitForSingleObject(rcx = handle, edx = ms), the code_hex model: INFINITE (edx == 0xFFFFFFFF) is satisfied (eax = 0), any other
        # timeout expires (eax = 0x102). Only rax changes.
        return ["{ " + push_ret + " s.gpr[0] = ((uint32_t)s.gpr[2] == 0xFFFFFFFFu) ? 0ULL : 0x102ULL;%s }" % pop_ret]
    if e["do"] == "sqrt":
        return ["{ " + push_ret + " s.set_x_f64(0, std::sqrt(s.x_f64(0)));%s }" % pop_ret]
    if e["do"] == "ceilf":
        return ["{ " + push_ret + " s.set_x_f32(0, std::ceil(s.x_f32(0)));%s }" % pop_ret]
    if e["do"] == "atan2":
        return ["{ " + push_ret + " s.set_x_f64(0, std::atan2(s.x_f64(0), s.x_f64(1)));%s }" % pop_ret]
    if e["do"] == "bswap32":
        return ["{ " + push_ret + " s.gpr[0] = __builtin_bswap32((uint32_t)s.gpr[1]);%s }" % pop_ret]
    if e["do"] == "nop":
        # An export that returns with every register the caller reads unchanged (__chkstk: the probe only commits stack pages).
        return ["{ " + push_ret + pop_ret + " }"]
    if e["do"] == "memcpy":
        # Win64 memcpy(rcx=dst, rdx=src, r8=n): push rdi, push rsi, rep movsb (byte writes, forward), rax=dst,
        # rcx=0; the pops restore rsi and rdi (16 bytes of stack), then the ret (8 more) for a call.
        return ["{ " + push_ret +
                " s.gpr[4] -= 8; s.wr(s.gpr[4], s.gpr[7], 8);"
                " s.gpr[4] -= 8; s.wr(s.gpr[4], s.gpr[6], 8);"
                " uint64_t _dst = s.gpr[1]; s.copy(_dst, s.gpr[2], s.gpr[8]);"
                " s.gpr[0] = _dst; s.gpr[1] = 0;"
                " s.gpr[4] += 16;%s }" % pop_ret]
    if e["do"] == "memmove":
        # Win64 memmove(rcx=dst, rdx=src, r8=n), the code_hex model register for register: push rdi, push rsi; backward
        # byte copy when src < dst < src + n, else forward; rax = dst, rcx = 0, r9 = src + n when dst > src.
        return ["{ " + push_ret +
                " s.gpr[4] -= 8; s.wr(s.gpr[4], s.gpr[7], 8);"
                " s.gpr[4] -= 8; s.wr(s.gpr[4], s.gpr[6], 8);"
                " uint64_t _dst = s.gpr[1], _src = s.gpr[2], _n = s.gpr[8];"
                " s.gpr[0] = _dst; if (_dst > _src) s.gpr[9] = _src + _n;"
                " s.copy(_dst, _src, _n, _dst > _src && _dst < _src + _n);"
                " s.gpr[1] = 0; s.gpr[4] += 16;%s }" % pop_ret]
    if e["do"] == "memset":
        # Win64 memset(rcx=dst, edx=c, r8=n), the code_hex model register for register: r9 = dst; push rdi (the slot keeps the
        # old rdi, as the harness's stack does); eax = edx; rcx = n; rep stosb (low byte, forward); rax = dst; pop rdi.
        # Left: rax = r9 = dst, rcx = 0; rdi, rdx and r8 unchanged. No flag is touched.
        return ["{ " + push_ret +
                " s.gpr[4] -= 8; s.wr(s.gpr[4], s.gpr[7], 8);"
                " uint64_t _dst = s.gpr[1], _n = s.gpr[8]; uint8_t _c = (uint8_t)s.gpr[2];"
                " s.gpr[9] = _dst;"
                " s.fill(_dst, _c, _n);"
                " s.gpr[0] = _dst; s.gpr[1] = 0; s.gpr[4] += 8;%s }" % pop_ret]
    if e["do"] == "vsprintf_s":
        # ucrtbase __stdio_common_vsprintf_s: pes_model_vsprintf_s (pes_stubs.hpp) mirrors vsprintf_model.s, the harness's code.
        return ["{ " + push_ret + " pes_model_vsprintf_s(s);%s }" % pop_ret]
    if e["do"] == "vsnprintf_s":
        # ucrtbase __stdio_common_vsnprintf_s: pes_model_vsnprintf_s (pes_stubs.hpp) mirrors vsnprintf_model.s (the seven-argument layout).
        return ["{ " + push_ret + " pes_model_vsnprintf_s(s);%s }" % pop_ret]
    if e["do"] == "strncmp":
        # ucrtbase strncmp(rcx = s1, rdx = s2, r8 = n): pes_model_strncmp (pes_stubs.hpp) mirrors strncmp_model.s register for register.
        return ["{ " + push_ret + " pes_model_strncmp(s);%s }" % pop_ret]
    if e["do"] == "toupper":
        # ucrtbase toupper(ecx = c): pes_model_toupper (pes_stubs.hpp) mirrors toupper_model.s register for register.
        return ["{ " + push_ret + " pes_model_toupper(s);%s }" % pop_ret]
    if e["do"] == "strlen":
        # ucrtbase strlen(rcx = s), the code_hex model register for register: pes_model_strlen (pes_stubs.hpp) mirrors strlen_model.s.
        return ["{ " + push_ret + " pes_model_strlen(s);%s }" % pop_ret]
    if e["do"] == "strcpy_s":
        # ucrtbase strcpy_s(rcx = dst, rdx = size, r8 = src), the code_hex model register for register: dst or size zero is EINVAL (0x16),
        # no write; src zero writes dst[0] = 0 then EINVAL; else the copy walks r9 from dst with r8 = src - dst, rdx counting the bytes
        # left (the NUL ends it first: rax 0); no room left is dst[0] = 0 and ERANGE (0x22).
        return ["{ " + push_ret + " uint64_t _d = s.gpr[1];"
                " if (_d == 0 || s.gpr[2] == 0) s.gpr[0] = 0x16ULL;"
                " else if (s.gpr[8] == 0) { s.wr(_d, 0, 1); s.gpr[0] = 0x16ULL; }"
                " else { s.gpr[9] = _d; s.gpr[8] -= _d;"
                "   for (;;) { uint64_t _a = s.rd(s.gpr[8] + s.gpr[9], 1); s.wr(s.gpr[9], _a, 1); s.gpr[9] += 1;"
                "     if (_a == 0) { s.gpr[0] = 0; break; }"
                "     s.gpr[2] -= 1; if (s.gpr[2] == 0) { s.wr(_d, 0, 1); s.gpr[0] = 0x22ULL; break; } } }"
                "%s }" % pop_ret]
    if e["do"] == "memcmp":
        # Win64 memcmp(rcx = a, rdx = b, r8 = n): pes_model_memcmp (pes_stubs.hpp) mirrors the import_stubs.json code_hex
        # register for register where a caller can see it (the scratch registers it leaves are spilled by callers).
        return ["{ " + push_ret + " pes_model_memcmp(s);%s }" % pop_ret]
    if e["do"] == "memchr":
        # Win64 memchr(rcx = p, dl = c, r8 = n): rax = the first byte equal to dl, or 0 (import_stubs.json code_hex; no stack
        # write); rcx ends at the found byte or one past the scan, r8 at the bytes left, as the model's inc/dec leave them.
        return ["{ " + push_ret +
                " uint64_t _p = s.gpr[1], _n = s.gpr[8]; uint8_t _c = (uint8_t)s.gpr[2]; s.gpr[0] = 0;"
                " for (; _n != 0; ++_p, --_n) if ((uint8_t)s.rd(_p, 1) == _c) { s.gpr[0] = _p; break; }"
                " s.gpr[1] = _p; s.gpr[8] = _n;%s }" % pop_ret]
    if e["do"] == "qpc":
        # BOOL QueryPerformanceCounter(LARGE_INTEGER *count): stores the import_stubs value at *rcx, returns TRUE.
        value = int(str(e["value"]), 0) & 0xFFFFFFFFFFFFFFFF
        return ["{ " + push_ret + (" s.wr(s.gpr[1], %dULL, 8); s.gpr[0] = 1;%s }" % (value, pop_ret))]
    if e["do"] == "sysinfo":
        # GetSystemInfo(rcx = SYSTEM_INFO *), the code_hex model register for register: three dword stores (dwPageSize +4, dwNumberOfProcessors
        # +0x20, dwAllocationGranularity +0x28), no register or flag touched.
        return ["{ " + push_ret + " s.wr(s.gpr[1] + 4ULL, 0x1000ULL, 4); s.wr(s.gpr[1] + 0x20ULL, 0x10ULL, 4);"
                " s.wr(s.gpr[1] + 0x28ULL, 0x10000ULL, 4);%s }" % pop_ret]
    if e["do"] == "tlsalloc":
        # TlsAlloc(), the code_hex model register for register: the lowest clear bit of PEB.TlsBitmapBits (PEB = gs:[0x60], bits at +0x328) is set
        # and returned (rax); rcx = the new bits (the old when all 64 are taken, rax = -1); rdx = the bsf result (the inverted bits, 0, when none).
        return ["{ " + push_ret + " uint64_t _peb = s.rd(s.gs_base + 0x60ULL, 8); uint64_t _bits = s.rd(_peb + 0x328ULL, 8);"
                " s.gpr[1] = _bits; s.gpr[2] = ~_bits;"
                " if (s.gpr[2] == 0) { s.gpr[0] = 0xFFFFFFFFULL; }"
                " else { uint64_t _i = (uint64_t)__builtin_ctzll(s.gpr[2]); s.gpr[2] = _i; s.gpr[1] = _bits | (1ULL << _i);"
                "   s.wr(_peb + 0x328ULL, s.gpr[1], 8); s.gpr[0] = _i; }%s }" % pop_ret]
    if e["do"] == "tebread":
        # DWORD read from the thread block at gs:[offset], zero-extended into rax (GetLastError: TEB.LastErrorValue).
        off = int(str(e["offset"]), 0)
        return ["{ " + push_ret + (" s.gpr[0] = (uint64_t)s.rd(s.gs_base + %dULL, 4);%s }" % (off, pop_ret))]
    if e["do"] == "set_last_error":
        # SetLastError(ecx), the code_hex model register for register: rax = the thread block's self pointer (gs:[0x30]), TEB.LastErrorValue
        # (+0x68) = ecx, no flag touched.
        return ["{ " + push_ret + " s.gpr[0] = s.rd(s.gs_base + 0x30ULL, 8); s.wr(s.gpr[0] + 0x68ULL, s.gpr[1], 4);%s }" % pop_ret]
    if e["do"] == "wc2mb":
        # WideCharToMultiByte, ASCII narrowing: the code_hex model register for register (r10 = out, r11 = cbOut, rax = n or 0, and on a copy rcx = n, dl = last byte).
        return ["{ " + push_ret + " uint64_t _o = s.rd(s.gpr[4] + 0x28ULL, 8); uint32_t _cb = (uint32_t)s.rd(s.gpr[4] + 0x30ULL, 4); uint32_t _n = (uint32_t)s.gpr[9];"
                " if (_n == 0xFFFFFFFFu) { _n = 0; while (s.rd(s.gpr[8] + 2ULL * _n, 2) != 0) ++_n; ++_n; }"
                " s.gpr[10] = _o; s.gpr[11] = _cb; s.gpr[0] = _n;"
                " if (_cb != 0) { if (_cb < _n) { s.gpr[0] = 0; } else { uint32_t _i = 0; uint8_t _b = (uint8_t)s.gpr[2];"
                " for (; _i < _n; ++_i) { _b = (uint8_t)s.rd(s.gpr[8] + 2ULL * _i, 1); s.wr(_o + _i, _b, 1); }"
                " s.gpr[1] = _i; s.gpr[2] = (s.gpr[2] & ~0xFFULL) | _b; } }%s }" % pop_ret]
    if e["do"] == "time64":
        # _time64(rcx = out): rax = the model's time; stored at *rcx when rcx != 0 (the code_hex model register for register).
        return ["{ " + push_ret + " s.gpr[0] = 1794205125ULL; if (s.gpr[1] != 0) s.wr(s.gpr[1], 1794205125ULL, 8);%s }" % pop_ret]
    if e["do"] == "cwd_w":
        # GetCurrentDirectoryW(ecx = size, rdx = buf), the code_hex model register for register (getcwd_model.s): size >= 4 stores the
        # drive root and its terminator at [rdx] and returns 3; else nothing is written and rax = 4, the required size with the terminator.
        return ["{ " + push_ret + " if ((uint32_t)s.gpr[1] < 4) { s.gpr[0] = 4ULL; } else { s.wr(s.gpr[2], 0x5C003A0043ULL, 8); s.gpr[0] = 3ULL; }%s }" % pop_ret]
    if e["do"] == "module_file_name":
        # GetModuleFileNameA(h, buf = rdx, size): the code_hex model register for register: the 14-byte stand-in image path and its terminator into [rdx], rax = 14.
        return ["{ " + push_ret + " s.wr(s.gpr[2], 0x30325345505C3A43ULL, 8); s.wr(s.gpr[2] + 8, 0x652E3132ULL, 4); s.wr(s.gpr[2] + 12, 0x6578ULL, 2); s.wr(s.gpr[2] + 14, 0ULL, 1); s.gpr[0] = 14ULL;%s }" % pop_ret]
    if e["do"] == "iob_func":
        # __acrt_iob_func(ecx), the code_hex model register for register: rax = 0x3000001000 + (uint32)ecx * 0x30, rcx = 0x3000001000.
        return ["{ " + push_ret + " s.gpr[0] = (uint64_t)(uint32_t)s.gpr[1] * 0x30ULL + 0x3000001000ULL; s.gpr[1] = 0x3000001000ULL;%s }" % pop_ret]
    if e["do"] == "tls_get":
        # TlsGetValue(index): TEB.TlsSlots[index] for index < 64 (x64 TEB +0x1480), else NULL.
        return ["{ " + push_ret + " uint64_t _i = (uint32_t)s.gpr[1];"
                " s.gpr[0] = _i < 64 ? s.rd(s.gs_base + 0x1480ULL + _i * 8, 8) : 0ULL;%s }" % pop_ret]
    if e["do"] == "tls_set":
        # TlsSetValue(index, value): TEB.TlsSlots[index] = value for index < 64; returns TRUE, else FALSE.
        return ["{ " + push_ret + " uint64_t _i = (uint32_t)s.gpr[1];"
                " if (_i < 64) s.wr(s.gs_base + 0x1480ULL + _i * 8, s.gpr[2], 8);"
                " s.gpr[0] = _i < 64 ? 1ULL : 0ULL;%s }" % pop_ret]
    # The three Wine models below mirror the hand-encoded code in import_stubs.json (code_hex) register for register:
    # the harness runs that code, so every register and byte the model leaves must match here (snapdiff compares them).
    if e["do"] == "srw_acquire_shared":
        # RtlAcquireSRWLockShared(rcx=lock): fast path only; [lock] += 0x10000; rax = rdx = old; rcx = new. The slow path
        # (exclusive or waiting bits) is int3 in the harness, so reaching it here is a trap, never a wrong value.
        return ["{ " + push_ret + " uint32_t _v = (uint32_t)s.rd(s.gpr[1], 4);"
                " if ((_v & 0xFFFFu) != 0) __builtin_trap();"
                " uint32_t _n = _v + 0x10000u; s.wr(s.gpr[1], (uint64_t)_n, 4);"
                " s.gpr[0] = _v; s.gpr[2] = _v; s.gpr[1] = _n;%s }" % pop_ret]
    if e["do"] == "srw_init":
        # RtlInitializeSRWLock(rcx=lock): the lock's pointer word is cleared (`mov qword ptr [rcx], 0; ret`); no register changes.
        return ["{ " + push_ret + " s.wr(s.gpr[1], 0ULL, 8);%s }" % pop_ret]
    if e["do"] == "srw_acquire_exclusive":
        # RtlAcquireSRWLockExclusive(rcx=lock), the code_hex model register for register and byte for byte: rsi and rbx pushed below the
        # return slot R (restored by the pops), the frame is 0x38 bytes (locals at R-0x48+0x2c: the dword, its high word 1, its low word
        # (low - 2) | 1); `lock add word [lock], 2`; a nonzero shared count (high word) is the int3 path (a trap here); the dword stored is
        # the locals' dword; rax = rdx = the dword read, rcx = the dword stored.
        return ["{ " + push_ret + " const uint64_t _R = s.gpr[4], _l = s.gpr[1];"
                " s.wr(_R - 8, s.gpr[6], 8); s.wr(_R - 16, s.gpr[3], 8);"
                " s.wr(_l, (uint64_t)(uint16_t)((uint16_t)s.rd(_l, 2) + 2u), 2);"
                " const uint32_t _v = (uint32_t)s.rd(_l, 4); const uint64_t _t = _R - 0x48 + 0x2c;"
                " s.wr(_t, (uint64_t)_v, 4);"
                " if ((_v >> 16) != 0) __builtin_trap();"
                " s.wr(_t + 2, 1ULL, 2); s.wr(_t, (uint64_t)(uint16_t)(((uint32_t)(uint16_t)_v - 2u) | 1u), 2);"
                " const uint32_t _n = (uint32_t)s.rd(_t, 4); s.wr(_l, (uint64_t)_n, 4);"
                " s.gpr[0] = _v; s.gpr[2] = _v; s.gpr[1] = _n;%s }" % pop_ret]
    if e["do"] == "srw_release_exclusive":
        # RtlReleaseSRWLockExclusive(rcx=lock), the code_hex model: rsi and rbx pushed below the return slot (restored); the dword read must
        # have bit 0 set and no other bit of its low word set (else int3: a trap here); the dword stored is the low word with bit 0 clear
        # and the high word zero; rax = the dword read, rdx = the dword stored, rcx = the lock; the wake routine is a plain return.
        return ["{ " + push_ret + " const uint64_t _R = s.gpr[4], _l = s.gpr[1];"
                " s.wr(_R - 8, s.gpr[6], 8); s.wr(_R - 16, s.gpr[3], 8);"
                " const uint32_t _b = (uint32_t)s.rd(_l, 4);"
                " if ((_b & 1u) == 0 || (_b & 0xFFFEu) != 0) __builtin_trap();"
                " const uint32_t _e = _b & 0xFFFEu; s.wr(_l, (uint64_t)_e, 4);"
                " s.gpr[0] = _b; s.gpr[2] = _e;%s }" % pop_ret]
    if e["do"] == "srw_release_shared":
        # RtlReleaseSRWLockShared(rcx=lock): fast path only; [lock] -= 0x10000 when bit 0 is clear and the shared count
        # is nonzero; rax = old; rdx = count - 1; r8 = new; rcx unchanged. Any other case is int3 in the harness: a trap.
        return ["{ " + push_ret + " uint32_t _v = (uint32_t)s.rd(s.gpr[1], 4);"
                " if ((_v & 1u) != 0 || (_v >> 16) == 0) __builtin_trap();"
                " uint32_t _n = _v - 0x10000u; s.wr(s.gpr[1], (uint64_t)_n, 4);"
                " s.gpr[0] = _v; s.gpr[2] = (uint64_t)((_v >> 16) - 1u); s.gpr[8] = _n;%s }" % pop_ret]
    if e["do"] == "fls_get":
        # FlsGetValue(ecx=index): the inlined Wine walk. index-1 > 0xFEE or a null FLS vector (TEB+0x17C8) is the failure
        # path (TEB+0x68 = 87, rax = 0); else the block walk (16<<k slots per block), value = block[k][rem+1] (0 for a null
        # block), TEB+0x68 = 0. Registers follow the machine code: rax, rcx, rdx, r8, r10 as the harness leaves them.
        return ["{ " + push_ret +
                " uint32_t _ix = (uint32_t)s.gpr[1]; s.gpr[0] = _ix;"
                " uint32_t _m1 = _ix - 1u; s.gpr[1] = _m1;"
                " bool _inv = _m1 > 0xFEEu; uint64_t _self = 0, _fls = 0; uint32_t _k = 0, _e = _ix, _ax = _ix;"
                " if (!_inv) { _self = s.rd(s.gs_base + 0x30ULL, 8); s.gpr[1] = _self; _fls = s.rd(_self + 0x17C8ULL, 8);"
                "   s.gpr[10] = _fls; _inv = (_fls == 0); }"
                " if (!_inv && _ix > 0xFu) { uint64_t _r8 = 0x10u;"
                "   do { _k += 1; _e -= (uint32_t)_r8; _r8 = (uint32_t)(0x10u << (_k & 31u)); } while (_e >= (uint32_t)_r8);"
                "   s.gpr[8] = _r8; s.gpr[1] = _k; _ax = _e; }"
                " else if (!_inv) { s.gpr[1] = 0; }"
                " if (!_inv) { s.gpr[0] = _ax;"
                "   uint64_t _blk = s.rd(_fls + 0x10ULL + (uint64_t)s.gpr[1] * 8ULL, 8); s.gpr[1] = _blk;"
                "   if (_blk != 0) { _ax += 1u; s.gpr[0] = _ax; s.gpr[1] = s.rd(_blk + (uint64_t)_ax * 8ULL, 8); }"
                "   s.gpr[0] = s.gpr[1]; s.gpr[2] = _self; s.wr(_self + 0x68ULL, 0, 4); }"
                " else { _self = s.rd(s.gs_base + 0x30ULL, 8); s.gpr[2] = _self; s.wr(_self + 0x68ULL, 87, 4); s.gpr[0] = 0; }"
                "%s }" % pop_ret]
    if e["do"] == "setlasterror":
        # RtlSetLastWin32Error(ecx): TEB.LastErrorValue (gs:[0x30]+0x68) = ecx; rax = the TEB self pointer (the machine code).
        return ["{ " + push_ret + " uint64_t _self = s.rd(s.gs_base + 0x30ULL, 8); s.gpr[0] = _self;"
                " s.wr(_self + 0x68ULL, s.gpr[1] & 0xFFFFFFFFULL, 4);%s }" % pop_ret]
    if e["do"] == "strcpy_s":
        # errno_t strcpy_s(rcx = dst, rdx = size, r8 = src), the code_hex model register for register: dst or size zero ->
        # EINVAL with no write; src zero -> *dst = 0 and EINVAL; else copy src to dst through its NUL (eax 0), or when size
        # runs out first *dst = 0 and ERANGE (0x22). Left: r8 = src - dst, r9 = the copy's end, rdx = the size left; rcx kept.
        return ["{ " + push_ret +
                " uint64_t _dst = s.gpr[1], _size = s.gpr[2], _src = s.gpr[8], _rc = 0x16;"
                " if (_dst != 0 && _size != 0) {"
                "   if (_src == 0) s.wr(_dst, 0, 1);"
                "   else {"
                "     uint64_t _p = _dst; _rc = 0x22; s.gpr[8] = _src - _dst;"
                "     do { uint8_t _b = (uint8_t)s.rd(s.gpr[8] + _p, 1); s.wr(_p, _b, 1); ++_p;"
                "          if (_b == 0) { _rc = 0; break; } } while (--_size != 0);"
                "     if (_rc == 0x22) s.wr(_dst, 0, 1);"
                "     s.gpr[9] = _p; s.gpr[2] = _size;"
                "   } }"
                " s.gpr[0] = _rc;%s }" % pop_ret]
    if e["do"] == "isnan":
        # ucrtbase _isnan(xmm0 = double): the code_hex model register for register. The caller's home slot [rsp+8] (the
        # callee's rsp+8 after the return address) takes the bits of x; rcx = |x| bits; rdx = +inf bits; rax = 0 or 1.
        return ["{ " + push_ret + " uint64_t _b = s.xmm[0][0]; s.wr(s.gpr[4] + 8ULL, _b, 8);"
                " s.gpr[1] = _b & 0x7FFFFFFFFFFFFFFFULL; s.gpr[2] = 0x7FF0000000000000ULL;"
                " s.gpr[0] = (s.gpr[1] > s.gpr[2]) ? 1ULL : 0ULL;%s }" % pop_ret]
    if e["do"] == "floorf":
        # floorf(xmm0 = float): roundss xmm0,xmm0,9 (the code_hex model): the low float is the floor, bits 32-127 stay.
        return ["{ " + push_ret + " s.set_x_f32(0, pes_model_floorf(s.x_f32(0)));%s }" % pop_ret]
    if e["do"] == "finite":
        # ucrtbase _finite(xmm0 = double): the code_hex model register for register. The home slot [rsp+8] takes the bits of x;
        # rcx = +inf bits; rax = ((|x| bits - +inf bits) >> 63) = 1 for a finite x, else 0.
        return ["{ " + push_ret + " uint64_t _b = s.xmm[0][0]; s.wr(s.gpr[4] + 8ULL, _b, 8);"
                " s.gpr[1] = 0x7FF0000000000000ULL;"
                " s.gpr[0] = ((_b & 0x7FFFFFFFFFFFFFFFULL) - s.gpr[1]) >> 63;%s }" % pop_ret]
    if e["do"] == "strstr":
        # VCRUNTIME140 strstr(rcx = hay, rdx = needle): the code_hex model register for register. r8 = needle; r9 / r10 are the
        # inner cursors of the last attempt; rcx ends at the match (or the hay's NUL); rax = the match or 0.
        return ["{ " + push_ret + " uint64_t _hay = s.gpr[1], _nd = s.gpr[2], _r9 = 0, _r10 = 0; bool _found = false;"
                " s.gpr[8] = _nd;"
                " for (;;) { _r9 = _hay; _r10 = _nd;"
                "   for (;;) { uint8_t _a = (uint8_t)s.rd(_r10, 1); if (_a == 0) { _found = true; break; }"
                "     if (_a != (uint8_t)s.rd(_r9, 1)) break; ++_r9; ++_r10; }"
                "   if (_found || (uint8_t)s.rd(_hay, 1) == 0) break; ++_hay; }"
                " s.gpr[1] = _hay; s.gpr[9] = _r9; s.gpr[10] = _r10; s.gpr[0] = _found ? _hay : 0ULL;%s }" % pop_ret]
    if e["do"] == "strchr":
        # VCRUNTIME140 strchr(rcx = s, dl = c): the code_hex model register for register. rcx ends at the match or at the NUL,
        # rax = that address, or 0 when the NUL is reached without a match (the terminating NUL is a match for c = 0).
        return ["{ " + push_ret + " uint64_t _p = s.gpr[1]; uint8_t _c = (uint8_t)s.gpr[2]; uint64_t _r = 0;"
                " for (;; ++_p) { uint8_t _a = (uint8_t)s.rd(_p, 1); if (_a == _c) { _r = _p; break; } if (_a == 0) break; }"
                " s.gpr[1] = _p; s.gpr[0] = _r;%s }" % pop_ret]
    if e["do"] == "strrchr":
        # VCRUNTIME140 strrchr(rcx = s, dl = c): the code_hex model register for register. rax = the last byte equal to c (the
        # terminating NUL included), else 0; rcx ends at the NUL.
        return ["{ " + push_ret + " uint64_t _p = s.gpr[1]; uint8_t _c = (uint8_t)s.gpr[2]; uint64_t _r = 0;"
                " for (;; ++_p) { uint8_t _a = (uint8_t)s.rd(_p, 1); if (_a == _c) _r = _p; if (_a == 0) break; }"
                " s.gpr[1] = _p; s.gpr[0] = _r;%s }" % pop_ret]
    if e["do"] == "virtualalloc":
        # KERNEL32 VirtualAlloc(rcx = addr, rdx = size, r8d = type), the code_hex model register for register. MEM_RESET (0x80000):
        # rax = addr, nothing else. MEM_COMMIT|MEM_RESERVE (0x3000) with addr 0: r10 = the arena cell, rax = the block (the cell,
        # or the arena's second 4 MiB block when it is 0), r9 = the cell's new value = block + the size rounded up to 4 MiB, which
        # is stored in the cell. Any other form is the model's int3: a trap here.
        base = _os_arena()["base"]
        return ["{ " + push_ret + " uint32_t _t = (uint32_t)s.gpr[8];"
                " if (_t == 0x80000u) s.gpr[0] = s.gpr[1];"
                " else { if (_t != 0x3000u || s.gpr[1] != 0) __builtin_trap();"
                " s.gpr[10] = %dULL; uint64_t _b = s.rd(s.gpr[10], 8); if (_b == 0) _b = %dULL;"
                " s.gpr[0] = _b; s.gpr[9] = ((s.gpr[2] + 0x3FFFFFULL) & 0xFFFFFFFFFFC00000ULL) + _b; s.wr(s.gpr[10], s.gpr[9], 8); }"
                "%s }" % (base, base + 0x400000, pop_ret)]
    if e["do"] == "virtualfree":
        # KERNEL32 VirtualFree(rcx = addr, rdx = size, r8d = type), the code_hex model: MEM_RELEASE (0x8000) or MEM_DECOMMIT (0x4000)
        # returns TRUE (eax = 1, rax's upper half zero), no byte written; any other type is the model's int3, a trap here.
        return ["{ " + push_ret + " uint32_t _t = (uint32_t)s.gpr[8]; if (_t != 0x8000u && _t != 0x4000u) __builtin_trap();"
                " s.gpr[0] = 1ULL;%s }" % pop_ret]
    if e["do"] == "fdtest":
        # ucrtbase _fdtest(rcx=float*): the code_hex model register for register. exp = the word at +2 & 0x7F80 (left in rdx);
        # all-ones exponent: 1 for an infinity (mantissa zero), else 2; else a zero is 0; else the exponent negated in dx
        # (rdx = that word) selects subnormal -2 (exponent 0) or normal -1. rax = the class, zero-extended.
        return ["{ " + push_ret + " uint32_t _hi = (uint32_t)s.rd(s.gpr[1] + 2ULL, 2), _lo = (uint32_t)s.rd(s.gpr[1], 2);"
                " uint32_t _exp = _hi & 0x7F80u; uint64_t _dx = _exp; uint32_t _r;"
                " if (_exp == 0x7F80u) _r = ((_hi & 0x7Fu) == 0 && _lo == 0) ? 1u : 2u;"
                " else if ((_hi & 0x7FFFu) == 0 && _lo == 0) _r = 0u;"
                " else { _dx = (uint32_t)(0u - _exp) & 0xFFFFu; _r = _exp != 0 ? 0xFFFFFFFFu : 0xFFFFFFFEu; }"
                " s.gpr[2] = _dx; s.gpr[0] = _r;%s }" % pop_ret]
    if e["do"] == "wait":
        # WaitForSingleObject(rcx = handle, edx = ms), the code_hex model: INFINITE (edx == 0xFFFFFFFF) is satisfied (eax = 0), any
        # other timeout expires (eax = 0x102). Only rax changes.
        return ["{ " + push_ret + " s.gpr[0] = ((uint32_t)s.gpr[2] == 0xFFFFFFFFu) ? 0ULL : 0x102ULL;%s }" % pop_ret]
    if e["do"] == "cs_init":
        # kernel32!InitializeCriticalSectionAndSpinCount(rcx = LPCRITICAL_SECTION, edx = spin count), the code_hex model
        # register for register: DebugInfo, RecursionCount, OwningThread and LockSemaphore are 0 and LockCount is -1 (free);
        # SpinCount = edx zero-extended; rdx = edx; rax = 1 (TRUE); rcx unchanged.
        return ["{ " + push_ret + " uint64_t _cs = s.gpr[1]; s.gpr[2] = (uint32_t)s.gpr[2];"
                " s.wr(_cs + 0x00, 0ULL, 8); s.wr(_cs + 0x08, 0xFFFFFFFFULL, 4); s.wr(_cs + 0x0C, 0ULL, 4);"
                " s.wr(_cs + 0x10, 0ULL, 8); s.wr(_cs + 0x18, 0ULL, 8); s.wr(_cs + 0x20, s.gpr[2], 8);"
                " s.gpr[0] = 1;%s }" % pop_ret]
    raise SystemExit("import_stubs.json: no translator model for do=%r (%s!%s)"
                     % (e["do"], slot["module"], slot["export"]))


# function VA -> {(site VA, image VA)}: the live reads of read-only image bytes each translated function still carries
# (Emitter.note_live_ro). gen_translated fails the generation on any: the GF runtime maps no image, so such a read returns 0.
LIVE_RO = {}
# The --locals form's facts by address, for regsets.summaries.
FACTS = {}

# Declared read-only tables (ro_tables.json): the extent of each table a register-formed read walks without a guard the
# translator can bound (a loop pointer, a parameter-driven index). Each is baked whole, so the read is the image's bytes.
# An entry with a "bound" note is NOT baked: a runtime binding serves it (the note names it), and the read stays live.
RO_TABLES = os.path.join(os.path.dirname(os.path.abspath(__file__)), "ro_tables.json")
_RO_WINDOWS = []


def ro_windows():
    """[(lo, hi, bound note or None)] of the declared tables (RO_TABLES)."""
    if not _RO_WINDOWS:
        with open(RO_TABLES) as f:
            _RO_WINDOWS.extend((int(t["va"], 0), int(t["va"], 0) + int(t["bytes"], 0), t.get("bound"))
                               for t in json.load(f))
    return _RO_WINDOWS


def live_reads(found):
    """The lint's findings (LIVE_RO shape in), as sorted (function VA, site VA, image VA)."""
    return sorted((fn, site, va) for fn, reads in found.items() for site, va in reads)


class Emitter:
    """One function body. Collects baked constants + switch tables."""
    def __init__(self, img, va, pilot):
        self.img = img
        self.va = va
        self.pilot = pilot  # set of "0x.." in-set callees
        self.consts = {}  # va -> bytes (image constants, VA-cited)
        self.tables = {}  # table VA -> {"words": [...], "base": va}
        self.siblings = set()  # in-set callees + tail targets referenced
        self.out = []  # body lines (labels included)
        self.lines = []  # body being emitted (set by emit_function)
        self.labels = set()
        self.guards = []
        self.cur = None  # index of the instruction being emitted
        self.ro_tabs = {}  # (window VA, span) -> bytes of baked table windows
        self.sw_tabs = {}  # window VA -> span: the byte map / dword table of each resolved JMP-reg switch (prepass)
        self.live_ro = set()  # (site VA, read VA): live reads of a read-only image address no bake served (lint, LIVE_RO)
        self.live = None  # live_flags(): per instruction, the flags a later one may read. None: all of them

    def return_va(self):
        """The address after the CALL being emitted. 0: the body ends with it (it does not return), or it is emitted alone."""
        after = self.lines[self.cur + 1][0] - self.lines[self.cur][0] if self.cur is not None and self.cur + 1 < len(self.lines) else 0
        return self.lines[self.cur + 1][0] if 0 < after <= MAX_INSN_BYTES else 0

    def note_live_ro(self, mp):
        """The read emitted live below goes through a base or index register that may hold an image VA (image_origins)
        and lands in a read-only section: the GF runtime maps no image there, so it reads 0. Record it for
        gen_translated's lint, unless a runtime binding serves it (a `bound` table in RO_TABLES)."""
        if self.cur is None or mp.get("seg"):
            return
        origins = [o for reg in (mp["base"], mp["index"]) if reg for o in image_origins(self, PARENT.get(reg, reg), self.cur)]
        if DIFFERENCE in origins:
            return
        for o in origins:
            if o == MIXED:
                continue
            v = o + mp["disp"]
            if not self.img.writable(v) and not any(lo <= v < hi and bound for lo, hi, bound in ro_windows()):
                self.live_ro.add((self.lines[self.cur][0], v))

    def bake(self, va, n):
        if (va, n) not in self.consts:
            self.consts[(va, n)] = self.img.read(va, n)
        return va

    def addr_expr(self, mp):
        terms = []
        if mp.get("seg") == "gs":
            terms.append("s.gs_base")  # the thread block: a per-thread base the caller sets (PesState::gs_base)
        if mp["base"] is not None:
            terms.append("(%s)" % reg_read(mp["base"]))
        if mp["index"] is not None:
            terms.append("((%s)*%dULL)"
                         % (reg_read(mp["index"]), mp["scale"]))
        if mp["disp"]:
            d = mp["disp"]
            terms.append("(0x%XULL)" % (d & 0xFFFFFFFFFFFFFFFF) if d >= 0 else "(0ULL - 0x%XULL)" % (-d))
        return ("(%s)" % " + ".join(terms)) if terms else "0ULL"

    def bake_window(self, mp, width, flt):
        """A register-formed read of a read-only image table that no guard bounds, whose every origin lies in a declared
        table (RO_TABLES): bake the hull of the declared tables holding it (the harness corpus drives a parameter-indexed
        read over a wide domain, and a wider window only adds image bytes) and read it at the address's offset into it.
        None when the read is not image-derived, lies in no declared table, is served by a runtime binding, or is a
        128-bit read."""
        if self.cur is None or width == 128 or mp.get("seg"):
            return None
        origins = [o for reg in (mp["base"], mp["index"]) if reg for o in image_origins(self, PARENT.get(reg, reg), self.cur)]
        if MIXED in origins or DIFFERENCE in origins:  # a candidate that no image holds: an ordinary memory read
            return None
        starts = {o + mp["disp"] for o in origins}
        if not starts or any(self.img.writable(v) for v in starts):
            return None
        held = [(lo, hi, bound) for lo, hi, bound in ro_windows() if all(lo <= v < hi for v in starts)]
        fit = [(lo, hi) for lo, hi, bound in held if not bound]
        if not fit or len(fit) < len(held):
            return None
        lo, span = min(l for l, _ in fit), max(h for _, h in fit) - min(l for l, _ in fit)
        n = 4 if (flt == "f32" or width == 32) else width // 8
        if flt == "f64":
            n = 8
        # A guard bounds the index: the hull must hold every byte the read can reach (its last index), else the read is not this
        # table's and the window would read 0 past its end (ro_rd). 1403AE220: a 0x1C00 table of another function, 0x80 short.
        count = bounded_index(self, PARENT.get(mp["index"], mp["index"]), self.cur) if mp["index"] else None
        if count is not None and max(starts) + (count - 1) * mp["scale"] + n > max(h for _, h in fit):
            return None
        self.ro_tabs[(lo, span)] = self.img.read(lo, span)
        rd = "ro_rd(k_t%X_%X, %d, (uint64_t)(%s) - 0x%XULL, %d)" % (lo, span, span, self.addr_expr(mp), lo, n)
        if flt == "f32":
            return "PesState::f32((uint32_t)%s)" % rd
        if flt == "f64":
            return "PesState::f64(%s)" % rd
        return rd

    def bake_ro(self, mp, width, flt, self_guard=False):
        """A register-indexed read of a read-only image table whose base is a
        LEA constant and whose index a guard bounds: bake the window the guard
        admits (build-time bytes, VA-cited). None when any part is unknown."""
        if self.cur is None or width == 128 or mp.get("seg"):  # a segment-relative read is never a baked table
            return None
        base = image_pointer(self, PARENT.get(mp["base"], mp["base"]), self.cur)
        count = (bounded_index if self_guard else _bounded_by_copy)(self, PARENT.get(mp["index"], mp["index"]), self.cur)
        if base is None:
            return None
        n = 4 if (flt == "f32" or width == 32) else width // 8
        if flt == "f64":
            n = 8
        start = base + mp["disp"]
        if count is not None:
            span = count * mp["scale"] + n
        elif start in self.sw_tabs:  # a switch's own table: its size is the prepass's, not a guard's
            span = self.sw_tabs[start]
        else:
            return None
        if not (BASE <= start and start + span <= BASE + self.img.size):
            return None
        if self.img.writable(start) or self.img.writable(start + span - 1):
            return None
        self.ro_tabs[(start, span)] = self.img.read(start, span)
        rd = "ro_rd(k_t%X_%X, %d, (uint64_t)(%s) * %dULL, %d)" % (
            start, span, span, reg_read(mp["index"]), mp["scale"], n)
        if flt == "f32":
            return "PesState::f32((uint32_t)%s)" % rd
        if flt == "f64":
            return "PesState::f64(%s)" % rd
        return rd

    def mem_val(self, memtxt, width, flt):
        """C expression reading memory. width in bits; flt in (None,'f32','f64')."""
        if "[" in memtxt:
            memtxt = memtxt[memtxt.find("[") + 1:memtxt.rfind("]")]
        mp = parse_mem(memtxt)
        if mp is None:
            return "/*BADMEM %s*/0ULL" % memtxt
        if mp["absolute"] is not None:
            va = mp["absolute"]
            if self.img.writable(va):
                # Writable section (.data etc.) or unknown: a live global
                # the harness maps (patch_addrs shadows, region linkage).
                # Never bake: read the same memory the harness provides.
                n = 4 if (flt == "f32" or width == 32) else width // 8
                if flt == "f64":
                    n = 8
                if width == 128:
                    return "s.rd128(0x%XULL)" % va
                if flt == "f32":
                    return "s.rdf(0x%XULL)" % va
                if flt == "f64":
                    return "s.rdd(0x%XULL)" % va
                return "s.rd(0x%XULL, %d)" % (va, n)
            if width == 128:
                self.bake(va, 16)
                return "(k_c%X)" % va
            n = 4 if (flt == "f32" or width == 32) else width // 8
            if flt == "f64":
                n = 8
            self.bake(va, n)
            if flt == "f32":
                return "k_c%X_f" % va
            if flt == "f64":
                return "PesState::f64(k_c%X_q)" % va
            if n == 8:
                return "k_c%X_q" % va
            if n == 4:
                return "k_c%X_w" % va
            if n == 2:
                return "k_c%X_h" % va
            return "k_c%X_b" % va
        if mp["base"] is not None and mp["index"] is None and self.cur is not None and not mp.get("seg"):
            # A base register holding an image VA makes the address a constant: read it as the absolute operand.
            c = image_pointer(self, PARENT.get(mp["base"], mp["base"]), self.cur)
            if c is not None and BASE <= c + mp["disp"] and c + mp["disp"] + width // 8 <= BASE + self.img.size \
                    and not self.img.writable(c + mp["disp"]):
                return self.mem_val("[0x%X]" % (c + mp["disp"]), width, flt)
        if mp["base"] is not None and mp["index"] is not None:
            baked = self.bake_ro(mp, width, flt)
            if baked is not None:
                return baked
        baked = self.bake_window(mp, width, flt)
        if baked is not None:
            return baked
        if mp["base"] is not None and mp["index"] is not None:
            # The hull (bake_window) does not cover a guard-bounded span (1403AE220): the window is the guard's own span.
            baked = self.bake_ro(mp, width, flt, self_guard=True)
            if baked is not None:
                return baked
        self.note_live_ro(mp)
        a = self.addr_expr(mp)
        if width == 128:
            return "s.rd128(%s)" % a
        if flt == "f32":
            return "s.rdf(%s)" % a
        if flt == "f64":
            return "s.rdd(%s)" % a
        return "s.rd(%s, %d)" % (a, width // 8)

    def mem_store(self, memtxt, expr, width, flt):
        if "[" in memtxt:
            memtxt = memtxt[memtxt.find("[") + 1:memtxt.rfind("]")]
        mp = parse_mem(memtxt)
        if mp is None:
            return "/*BADMEM-STORE %s*/(void)0;" % memtxt
        if mp["absolute"] is not None:
            # Absolute stores hit writable .data globals (live state): the
            # diff main maps the image VA range writable, seeded from the
            # user's image, so the store is observable like the harness.
            va = mp["absolute"]
            if flt == "f32":
                return "s.wrf(0x%XULL, (float)(%s));" % (va, expr)
            if flt == "f64":
                return "s.wrd(0x%XULL, (double)(%s));" % (va, expr)
            return "s.wr(0x%XULL, (uint64_t)(%s), %d);" % (va, expr,
                                                           width // 8)
        a = self.addr_expr(mp)
        if flt == "f32":
            return "s.wrf(%s, (float)(%s));" % (a, expr)
        if flt == "f64":
            return "s.wrd(%s, (double)(%s));" % (a, expr)
        if width == 128:
            return "s.wr128(%s, %s);" % (a, expr)
        return "s.wr(%s, (uint64_t)(%s), %d);" % (a, expr, width // 8)

    # ---- integer ALU ----
    def flags(self, **exprs):
        """The statements setting the flags this instruction writes, for those a later instruction may read (live_flags)."""
        live = ALL_FLAGS if self.live is None else self.live[self.cur]
        return "".join(" s.%s = %s;" % (f, exprs[f]) for f in ("zf", "sf", "cf", "of", "pf") if f in exprs and FLAG_BIT[f] & live)

    def result_flags(self, w, **more):
        """flags() with ZF, SF and PF taken from the w-bit result _r."""
        return self.flags(zf="(_r == 0)", sf="((_r >> %d) & 1)" % (w - 1), pf="!__builtin_parityll(_r & 0xFF)", **more)

    def emit_alu(self, mnem, ops):
        """Integer instructions. Returns [str], or None to fall through."""
        m = mnem.upper()
        if m in ("MOV", "MOVABS"):
            return self.do_mov(ops, 0)
        if m in ("MOVSX", "MOVSXD"):
            return self.do_mov(ops, "sx")
        if m == "MOVZX":
            return self.do_mov(ops, "zx")
        if m == "LEA":
            return self.do_lea(ops)
        if m == "XCHG":
            return self.do_xchg(ops)
        if m in ("ADD", "SUB", "CMP", "TEST", "AND", "OR", "XOR", "ADC", "SBB"):
            return self.do_logical(m, ops)
        if m in ("INC", "DEC", "NEG", "NOT"):
            return self.do_unary(m, ops)
        if m in ("SHL", "SHR", "SAR"):
            return self.do_shift(m, ops)
        if m in ("ROR", "ROL"):
            return self.do_rotate(m, ops)
        if m in ("SHLD", "SHRD"):
            return self.do_double_shift(m, ops)
        if m in ("RCL", "RCR"):
            return self.do_rotate_carry(m, ops)
        if m in ("STC", "CLC", "CMC"):
            return ["s.cf = %s;" % {"STC": "true", "CLC": "false", "CMC": "!s.cf"}[m]]
        if m == "PUSHFQ":
            # RFLAGS as the flags the translator tracks (CF, PF, ZF, SF, OF) plus the always-set bit 1 and IF (user mode); AF, DF, TF read 0.
            return ["s.push(0x202ULL | (s.cf ? 1ULL : 0ULL) | (s.pf ? 4ULL : 0ULL) | (s.zf ? 0x40ULL : 0ULL)"
                    " | (s.sf ? 0x80ULL : 0ULL) | (s.of ? 0x800ULL : 0ULL));"]
        if m == "POPFQ":
            return ["{ uint64_t _f = s.pop(); s.cf = (_f & 1) != 0; s.pf = (_f & 4) != 0;"
                    " s.zf = (_f & 0x40) != 0; s.sf = (_f & 0x80) != 0; s.of = (_f & 0x800) != 0; }"]
        if m in ("XADD", "CMPXCHG"):
            return self.do_xadd(m, ops)
        if m in ("IMUL", "MUL"):
            return self.do_mul(m, ops)
        if m == "BSWAP":
            w = self.op_width(ops[0])
            return [reg_write(ops[0], "(uint64_t)__builtin_bswap%d((uint%d_t)(%s))" % (w, w, reg_read(ops[0].strip().lower())))]
        if m in ("BSF", "BSR"):
            return self.do_bitscan(m, ops)
        if m in ("BT", "BTC", "BTR", "BTS"):
            return self.do_bit(m, ops)
        if m in ("CDQE", "CDQ", "CQO", "CWD", "CBW", "CWDE"):
            return self.do_extend(m)
        if m == "PUSH":
            return ["s.push(%s);" % self.val_of(ops[0], 64)]  # the operand is read before RSP moves (`push [rsp]`)
        if m == "POP":
            if "[" in ops[0] and "rsp" in ops[0].lower():  # RSP moves before the address is taken
                return ["{ const uint64_t _v = s.pop(); %s }" % self.write(ops[0], "_v", 64)]
            return [self.write(ops[0], "s.pop()", 64)]
        if m == "LEAVE":
            return ["s.gpr[4] = s.gpr[5]; s.gpr[5] = s.pop();"]
        if m == "NOP":
            return ["(void)0;"]
        return None

    def op_width(self, dst, src=None):
        """Width from the destination operand (reg name or ptr size)."""
        d = dst.strip().lower()
        if d in GPR:
            return 64
        if d in SUB:
            return SUB[d][1]
        mm = re.match(r"(byte|word|dword|qword|xmmword|ymmword)\s+ptr",
                      d)
        if mm:
            return {"byte": 8, "word": 16, "dword": 32, "qword": 64,
                    "xmmword": 128, "ymmword": 256}[mm.group(1)]
        mm = re.match(r"(byte|word|dword|qword|xmmword)\s*\[", d)
        if mm:
            return {"byte": 8, "word": 16, "dword": 32, "qword": 64,
                    "xmmword": 128}[mm.group(1)]
        if d.startswith("xmm") and "[" not in d:
            return 128
        return 64

    def val_of(self, op, width, sx=False):
        """C value expression for source operand (imm/reg/mem)."""
        o = op.strip()
        if is_imm(o):
            v = imm_val(o)
            return "(%dULL)" % (v & 0xFFFFFFFFFFFFFFFF) if v >= 0 else \
                "(0ULL - %dULL)" % (-v)
        if o.lower() in REGSET and "xmm" not in o.lower():
            e = reg_read(o)
            if sx and width < 64:
                e = sext(e, width)
            return e
        if o.lower().startswith("xmm") and "[" not in o.lower():
            # Bare xmm source in integer context (MOVD eax,xmm2): the
            # low 32 bits of lane 0.
            return "((uint64_t)(uint32_t)s.xmm[%d][0])" % int(o.lower()[3:])
        # memory
        return self.mem_val(o, width, None)

    def arg(self, op, w, written=False):
        """val_of(op) as a value of w bits (a negative immediate is cut to them). written: the instruction also writes op, so an
        absolute memory operand is read from live memory, never from the baked image."""
        o = op.strip()
        if is_imm(o):
            return "%dULL" % (imm_val(o) & ((1 << w) - 1))
        if written and "[" in o:
            mp = parse_mem(o[o.find("[") + 1:o.rfind("]")])
            if mp is not None and mp["absolute"] is not None:
                return "s.rd(0x%XULL, %d)" % (mp["absolute"], w // 8)
        return "(uint64_t)(%s)" % self.val_of(o, w)

    def write(self, dst, expr, w):
        """The statement storing the w-bit expr in a register or memory operand."""
        return self.mem_store(dst[dst.find("["):], expr, w, None) if "[" in dst else reg_write(dst, expr)

    def do_mov(self, ops, ext):
        dst, src = ops[0], ops[1]
        w = self.op_width(dst, src)
        if "xmm" in dst.lower() or "xmm" in src.lower():
            return None  # vector path handles these
        if "[" in dst:
            return [self.write(dst, self.val_of(src, w), w)]
        # MOVZX/MOVSX read as many bytes as the SOURCE operand has (MOVZX eax, byte ptr [..] reads one); MOVSXD reads a dword.
        sw = self.op_width(src) if ext else w
        if ext == "sx" and "[" in src and sw == 64:
            sw = 32
        v = self.val_of(src, sw)
        return [reg_write(dst, sext(v, sw) if ext == "sx" else v)]

    def do_lea(self, ops):
        dst, src = ops[0], ops[1]
        mp = parse_mem(src[src.find("[") + 1:src.rfind("]")])
        return [reg_write(dst, self.addr_expr(dict(mp, seg=None)))]  # an effective address leaves the segment base out

    def do_xchg(self, ops):
        a, b = ops[0], ops[1]
        w = self.op_width(a)
        return ["{ uint64_t _t = %s; %s %s }" % (self.arg(a, w, written=True), self.write(a, self.val_of(b, w), w), self.write(b, "_t", w))]

    def do_logical(self, m, ops):
        dst = ops[0]
        w = self.op_width(dst, ops[1] if len(ops) > 1 else None)
        if w == 128:
            return None
        mm = "0x%XULL" % ((1 << w) - 1)
        stores = m not in ("CMP", "TEST")
        a, b = self.arg(dst, w, written=stores), self.arg(ops[1], w)
        store = " " + self.write(dst, "_r", w) if stores else ""
        if m in ("AND", "OR", "XOR", "TEST"):
            fl = self.result_flags(w, cf="false", of="false")
            if not fl and not store:
                return ["(void)0;"]
            op = {"AND": "&", "TEST": "&", "OR": "|", "XOR": "^"}[m]
            return ["{ uint64_t _r = %s %s %s;%s%s }" % (a, op, b, fl, store)]
        add = m in ("ADD", "ADC")
        carry = " %s (uint64_t)s.cf" % ("+" if add else "-") if m in ("ADC", "SBB") else ""
        # OF: both operands agree in sign and the result does not (add), or they differ and the result has b's sign (subtract).
        of = "(((_a ^ %s_b) & (_a ^ _r)) >> %d) & 1" % ("~" if add else "", w - 1)
        if carry:
            cf = "(_r < _a || (s.cf && _r == _a))" if add else "(_a < _b || (s.cf && _a == _b))"
        else:
            cf = "(_r < _a)" if add else "(_a < _b)"
        fl = self.result_flags(w, cf=cf, of=of)
        if not fl and not store:
            return ["(void)0;"]
        return ["{ uint64_t _a = %s, _b = %s, _r = (_a %s _b%s) & %s;%s%s }" % (a, b, "+" if add else "-", carry, mm, fl, store)]

    def do_unary(self, m, ops):
        dst = ops[0]
        w = self.op_width(dst)
        mm, top = "0x%XULL" % ((1 << w) - 1), "0x%XULL" % (1 << (w - 1))
        a, store = self.arg(dst, w, written=True), self.write(dst, "_r", w)
        if m == "NOT":
            return ["{ uint64_t _r = ~%s & %s; %s }" % (a, mm, store)]
        if m == "NEG":
            r, fl = "(0ULL - _a)", self.result_flags(w, cf="(_a != 0)", of="(_a == %s)" % top)
        elif m == "INC":  # CF is untouched; OF: the largest positive value became the smallest negative one
            r, fl = "(_a + 1)", self.result_flags(w, of="(_r == %s)" % top)
        else:
            r, fl = "(_a - 1)", self.result_flags(w, of="(_a == %s)" % top)
        return ["{ uint64_t _a = %s, _r = %s & %s;%s %s }" % (a, r, mm, fl, store)]

    def do_shift(self, m, ops):
        """SHL, SHR, SAR. x86 masks the count to 5 bits (6 for 64-bit operands), so a byte or word shifted by 8 to 31 is zeroed
        (SHL, SHR) or sign-filled (SAR). A zero count changes no flag; OF is defined for a count of 1 only."""
        dst = ops[0]
        w = self.op_width(dst)
        mm, cmask = "0x%XULL" % ((1 << w) - 1), 63 if w == 64 else 31
        a, store = self.arg(dst, w, written=True), self.write(dst, "_r", w)
        c = ops[1].strip() if len(ops) > 1 else "1"
        n = "%d" % (imm_val(c) & cmask) if is_imm(c) else "_n"
        if n == "0":
            return ["{ uint64_t _r = %s; %s }" % (a, store)] if w == 32 and "[" not in dst else ["(void)0;"]
        if m == "SHL":
            r, cf, of = "(_a << %s) & %s" % (n, mm), "(%s <= %d && ((_a >> (%d - %s)) & 1))" % (n, w, w, n), \
                "((_r ^ _a) >> %d) & 1" % (w - 1)
        elif m == "SHR":
            r, cf, of = "_a >> %s" % n, "(_a >> (%s - 1)) & 1" % n, "(_a >> %d) & 1" % (w - 1)
        else:
            a = "(uint64_t)%s" % sext(a, w)
            r, cf, of = "(uint64_t)((int64_t)_a >> %s) & %s" % (n, mm), "((int64_t)_a >> (%s - 1)) & 1" % n, "false"
        if n != "_n":
            return ["{ uint64_t _a = %s, _r = %s;%s %s }" % (a, r, self.result_flags(w, cf=cf, of=of), store)]
        fl = self.result_flags(w, cf=cf, of="(%s)" % of)
        return ["{ uint64_t _n = s.gpr[1] & %d, _a = %s, _r = %s;%s %s }" % (cmask, a, r, " if (_n) {%s }" % fl if fl else "", store)]

    def do_rotate(self, m, ops):
        dst = ops[0]
        w = self.op_width(dst)
        mm = "0x%XULL" % ((1 << w) - 1)
        # Count masked to 5 bits (6 for 64-bit), then taken modulo the width.
        c = self.arg(ops[1], 8) if len(ops) > 1 else "1ULL"
        r = "((_a >> _k) | (_a << (%d - _k)))" % w if m == "ROR" else "((_a << _k) | (_a >> (%d - _k)))" % w
        top = "((_r >> %d) & 1)" % (w - 1)
        cf, of = (top, "(%s ^ ((_r >> %d) & 1))" % (top, w - 2)) if m == "ROR" else ("(_r & 1)", "(%s ^ (_r & 1))" % top)
        cfl, ofl = self.flags(cf=cf), self.flags(of=of)
        fl = (" if (_n) {%s }" % cfl if cfl else "") + (" if (_n == 1) {%s }" % ofl if ofl else "")
        return ["{ uint64_t _a = %s, _n = %s & %dULL, _k = _n %% %d, _r = _k ? %s & %s : _a;%s %s }"
                % (self.arg(dst, w, written=True), c, 63 if w == 64 else 31, w, r, mm, fl, self.write(dst, "_r", w))]

    def do_double_shift(self, m, ops):
        # SHLD/SHRD dst, src, count: the count is masked to 5 bits (6 for 64-bit operands); a zero count changes nothing. SHRD shifts dst right
        # and fills from src's low bits (CF = the last bit out of dst); SHLD shifts left and fills from src's high bits.
        dst, src = ops[0], ops[1]
        w = self.op_width(dst)
        mm = "0x%XULL" % ((1 << w) - 1)
        if m == "SHRD":
            r, cf = "((_a >> _n) | (_b << (%d - _n))) & %s" % (w, mm), "((_a >> (_n - 1)) & 1)"
        else:
            r, cf = "((_a << _n) | (_b >> (%d - _n))) & %s" % (w, mm), "((_a >> (%d - _n)) & 1)" % w
        ofl = self.flags(of="((_r ^ _a) >> %d) & 1" % (w - 1))
        return ["{ uint64_t _a = %s, _b = %s, _n = %s & %dULL;" % (self.arg(dst, w, written=True), self.arg(src, w), self.arg(ops[2], 8),
                                                                  63 if w == 64 else 31),
                "  if (_n != 0 && _n <= %d) { uint64_t _r = _n == %d ? _b : %s;%s%s %s } }"
                % (w, w, r, self.result_flags(w, cf=cf), " if (_n == 1) {%s }" % ofl if ofl else "", self.write(dst, "_r", w))]

    def do_rotate_carry(self, m, ops):
        # RCL/RCR dst, count: a rotate through CF, so a (width + 1)-bit rotate by count mod (width + 1) (count masked to 5 bits, 6 for 64-bit).
        # CF = the bit rotated out; for count 1, OF = RCL: new MSB xor new CF, RCR: the two top bits of the result xor.
        dst = ops[0]
        w = self.op_width(dst)
        c = self.arg(ops[1], 8) if len(ops) > 1 else "1ULL"
        if m == "RCR":
            rot = "((_v >> _k) | (_v << (%d - _k))) & _m" % (w + 1)
            of = "(((_r >> %d) ^ (_r >> %d)) & 1) != 0" % (w - 1, w - 2)
        else:
            rot = "((_v << _k) | (_v >> (%d - _k))) & _m" % (w + 1)
            of = "(((_r >> %d) & 1) ^ (_cf ? 1 : 0)) != 0" % (w - 1)
        return ["{ uint64_t _a = %s, _n = %s & %dULL, _k = _n %% %d;" % (self.arg(dst, w, written=True), c, 63 if w == 64 else 31, w + 1),
                "  if (_k != 0) {",
                "    unsigned __int128 _v = ((unsigned __int128)(s.cf ? 1 : 0) << %d) | _a;" % w,
                "    unsigned __int128 _m = (((unsigned __int128)1) << %d) - 1;" % (w + 1),
                "    _v = %s;" % rot,
                "    uint64_t _r = (uint64_t)_v & 0x%XULL; bool _cf = ((_v >> %d) & 1) != 0;" % ((1 << w) - 1, w),
                "    s.cf = _cf;",
                "    if (_n == 1) s.of = %s;" % of,
                "    " + self.write(dst, "_r", w),
                "  }", "}"]

    def do_xadd(self, m, ops):
        # LOCK is dropped by emit_function (single-threaded harness).
        dst, src = ops[0], ops[1]
        w = self.op_width(dst, src)
        mm = "0x%XULL" % ((1 << w) - 1)
        d, sv = self.arg(dst, w, written=True), self.arg(src, w)
        if m == "XADD":  # tmp = dst + src; src = old dst; dst = tmp. Flags as ADD.
            fl = self.result_flags(w, cf="(_r < _a)", of="((~(_a ^ _b) & (_a ^ _r)) >> %d) & 1" % (w - 1))
            both = [reg_write(src, "_a"), self.write(dst, "_r", w)]
            if "[" in dst and re.search(r"gpr\[%d\]" % reg_parent(src)[0], self.addr_expr(parse_mem(dst[dst.find("[") + 1:dst.rfind("]")]))):
                both.reverse()  # the register is part of the address
            return ["{ uint64_t _a = %s, _b = %s, _r = (_a + _b) & %s;%s %s %s }" % (d, sv, mm, fl, *both)]
        # CMPXCHG: flags as CMP(accumulator, dst); equal: dst = src, else accumulator = dst.
        acc = {8: "al", 16: "ax", 32: "eax", 64: "rax"}[w]
        fl = self.result_flags(w, cf="(_a < _d)", of="(((_a ^ _d) & (_a ^ _r)) >> %d) & 1" % (w - 1))
        return ["{ uint64_t _a = %s, _d = %s, _s = %s, _r = (_a - _d) & %s;%s" % (self.arg(acc, w), d, sv, mm, fl),
                "  if (_r == 0) { %s } else { %s } }" % (self.write(dst, "_s", w), reg_write(acc, "_d"))]

    def do_div(self, m, ops):
        """DIV / IDIV of 8, 16, 32 or 64 bits. The dividend is AX, DX:AX, EDX:EAX or RDX:RAX; the quotient and the
        remainder go to AL and AH, AX and DX, EAX and EDX, RAX and RDX (32-bit results zero-extend). Flags are
        undefined. A zero divisor or a quotient that does not fit traps (#DE): the harness never reaches one."""
        o = ops[0]
        w = self.op_width(o)
        div = self.val_of(o, w)
        mask = {8: "0xFFULL", 16: "0xFFFFULL", 32: "0xFFFFFFFFULL",
                64: "0xFFFFFFFFFFFFFFFFULL"}[w]
        if m == "DIV":
            num = {8: "(unsigned __int128)(s.gpr[0] & 0xFFFFULL)",
                   16: "(((unsigned __int128)(s.gpr[2] & 0xFFFFULL) << 16) | (s.gpr[0] & 0xFFFFULL))",
                   32: "(((unsigned __int128)(s.gpr[2] & 0xFFFFFFFFULL) << 32) | (s.gpr[0] & 0xFFFFFFFFULL))",
                   64: "(((unsigned __int128)s.gpr[2] << 64) | s.gpr[0])"}[w]
            head = "unsigned __int128 _n = %s, _d = (uint64_t)(%s) & %s;" % (num, div, mask)
            body = ("if (_d == 0) __builtin_trap(); "
                    "unsigned __int128 _q = _n / _d, _r = _n %% _d; "
                    "if ((_q >> %d) != 0) __builtin_trap();" % w)
        else:
            num = {8: "(__int128)(int16_t)(uint16_t)(s.gpr[0] & 0xFFFFULL)",
                   16: "(__int128)(int32_t)(uint32_t)(((uint32_t)(s.gpr[2] & 0xFFFFULL) << 16) | "
                       "(uint32_t)(s.gpr[0] & 0xFFFFULL))",
                   32: "(__int128)(int64_t)(((uint64_t)(uint32_t)s.gpr[2] << 32) | (uint32_t)s.gpr[0])",
                   64: "(__int128)(((unsigned __int128)s.gpr[2] << 64) | s.gpr[0])"}[w]
            ity = {8: "int8_t", 16: "int16_t", 32: "int32_t", 64: "int64_t"}[w]
            head = "__int128 _n = %s, _d = (__int128)(%s)((uint64_t)(%s));" % (num, ity, div)
            body = ("if (_d == 0) __builtin_trap(); "
                    "if (_d == -1 && _n == (__int128)((unsigned __int128)1 << 127)) __builtin_trap(); "
                    "__int128 _q = _n / _d, _r = _n %% _d; "
                    "if (_q < -((__int128)1 << %d) || _q >= ((__int128)1 << %d)) __builtin_trap();"
                    % (w - 1, w - 1))
        write = {8: "s.gpr[0] = (s.gpr[0] & ~0xFFFFULL) | ((uint64_t)_q & 0xFFULL) | (((uint64_t)_r & 0xFFULL) << 8);",
                 16: "s.gpr[0] = (s.gpr[0] & ~0xFFFFULL) | ((uint64_t)_q & 0xFFFFULL); "
                     "s.gpr[2] = (s.gpr[2] & ~0xFFFFULL) | ((uint64_t)_r & 0xFFFFULL);",
                 32: "s.gpr[0] = (uint64_t)(uint32_t)_q; s.gpr[2] = (uint64_t)(uint32_t)_r;",
                 64: "s.gpr[0] = (uint64_t)_q; s.gpr[2] = (uint64_t)_r;"}[w]
        return ["{ %s %s %s }" % (head, body, write)]

    def do_string(self, m, rep):
        """STOS and MOVS, REP-prefixed or single, and LODS. The direction flag is clear (the ABI): RDI and RSI step up by the
        element size. A REP count runs in RCX and leaves it at zero. Flags are untouched."""
        n = {"B": 1, "W": 2, "D": 4, "Q": 8}[m[-1]]
        if m.startswith("STOS"):
            val = {1: "0xFFULL", 2: "0xFFFFULL", 4: "0xFFFFFFFFULL", 8: "0xFFFFFFFFFFFFFFFFULL"}[n]
            step = "s.wr(s.gpr[7], s.gpr[0] & %s, %d); s.gpr[7] += %d;" % (val, n, n)
        elif m.startswith("LODS"):
            step = "%s s.gpr[6] += %d;" % (reg_write({1: "al", 2: "ax", 4: "eax", 8: "rax"}[n], "s.rd(s.gpr[6], %d)" % n), n)
        else:
            step = "s.wr(s.gpr[7], s.rd(s.gpr[6], %d), %d); s.gpr[6] += %d; s.gpr[7] += %d;" % (n, n, n, n)
        if rep:
            return ["{ uint64_t _c = s.gpr[1]; while (_c != 0) { %s --_c; } s.gpr[1] = 0; }" % step]
        return ["{ %s }" % step]

    def do_string_compare(self, m, until):
        """SCAS and CMPS: the flags of rax's low element - [rdi], and of [rsi] - [rdi]. `until` is the ZF that ends the REPE or REPNE
        form before its count in RCX does (None: a single one). A count of zero compares nothing and leaves the flags."""
        n = {"B": 1, "W": 2, "D": 4, "Q": 8}[m[-1]]
        w = 8 * n
        left, step = ("s.gpr[0]", "") if m.startswith("SCAS") else ("s.rd(s.gpr[6], %d)" % n, " s.gpr[6] += %d;" % n)
        one = "uint%d_t _a = (uint%d_t)%s, _b = (uint%d_t)s.rd(s.gpr[7], %d), _r = (uint%d_t)(_a - _b); s.gpr[7] += %d;%s%s" % (
            w, w, left, w, n, w, n, step, self.result_flags(w, cf="(_a < _b)", of="((((_a ^ _b) & (_a ^ _r)) >> %d) & 1)" % (w - 1)))
        if until is None:
            return ["{ %s }" % one]
        return ["while (s.gpr[1] != 0) { --s.gpr[1]; %s if ((_r == 0) == %s) break; }" % (one, "true" if until else "false")]

    def do_bitscan(self, m, ops):
        """BSF / BSR r, r/m (16, 32 or 64 bits). ZF = (source == 0). A zero source leaves the destination
        unchanged (SDM: undefined; the hardware and the harness both keep it). Otherwise the destination
        gets the index of the lowest (BSF) or highest (BSR) set bit."""
        dst, src = ops[0], ops[1]
        idx = "__builtin_ctzll(_s)" if m == "BSF" else "(63 - __builtin_clzll(_s))"
        return ["{ uint64_t _s = %s;%s if (_s) { %s } }" % (self.arg(src, self.op_width(dst)), self.flags(zf="(_s == 0)"),
                                                          reg_write(dst, "(uint64_t)(%s)" % idx))]

    def do_mul(self, m, ops):
        if len(ops) == 1:
            # One operand: AL*r8->AX, AX*r16->DX:AX, EAX*r32->EDX:EAX, RAX*r64->RDX:RAX. A 32-bit destination zero-extends RAX and RDX;
            # the 8- and 16-bit forms keep the other bits. CF = OF = the product does not fit the low half (sign-extended for IMUL).
            w = self.op_width(ops[0])
            ty = "%sint%d_t" % ("u" if m == "MUL" else "", w)
            wide = "%s__int128" % ("unsigned " if m == "MUL" else "")
            write = {8: "s.gpr[0] = (s.gpr[0] & ~0xFFFFULL) | (uint16_t)_p;",
                     16: "s.gpr[0] = (s.gpr[0] & ~0xFFFFULL) | (uint16_t)_p; s.gpr[2] = (s.gpr[2] & ~0xFFFFULL) | (uint16_t)(_p >> 16);",
                     32: "s.gpr[0] = (uint32_t)_p; s.gpr[2] = (uint32_t)(_p >> 32);",
                     64: "s.gpr[0] = (uint64_t)_p; s.gpr[2] = (uint64_t)(_p >> 64);"}[w]
            over = "((%s)(%s)_p != _p)" % (wide, ty)
            return ["{ %s _p = (%s)(%s)s.gpr[0] * (%s)(%s)(%s);%s %s }"
                    % (wide, wide, ty, wide, ty, self.val_of(ops[0], w), self.flags(cf=over, of=over), write)]
        # IMUL r, r/m and IMUL r, r/m, imm: the low half; CF = OF = the full product does not fit it.
        dst, a, b = ops[0], ops[-2], ops[-1]
        w = self.op_width(dst)
        over = "((__int128)(int%d_t)_p != _p)" % w
        return ["{ __int128 _p = (__int128)(int%d_t)(%s) * (int%d_t)(%s);%s %s }"
                % (w, self.val_of(a, w), w, self.val_of(b, w), self.flags(cf=over, of=over), reg_write(dst, "(uint64_t)_p"))]

    def do_bit(self, m, ops):
        dst = ops[0]
        w = self.op_width(dst)
        if "[" in dst and not is_imm(ops[1]):
            return ["/*UNHANDLED %s %s*/(void)0;" % (m, ops)]  # a register bit offset reaches past the operand: no such code in scope
        store = "" if m == "BT" else " " + self.write(dst, {"BTC": "_a ^ (1ULL << _b)", "BTR": "_a & ~(1ULL << _b)", "BTS": "_a | (1ULL << _b)"}[m], w)
        return ["{ uint64_t _a = %s, _b = %s & %d;%s%s }"
                % (self.arg(dst, w, written=m != "BT"), self.arg(ops[1], 8), w - 1, self.flags(cf="((_a >> _b) & 1)"), store)]

    def do_extend(self, m):
        return ["s.gpr[%d] = %s;" % {
            "CBW": (0, "(s.gpr[0] & ~0xFFFFULL) | (uint16_t)(int8_t)s.gpr[0]"),
            "CWDE": (0, "(uint32_t)(int16_t)s.gpr[0]"),
            "CDQE": (0, "(uint64_t)(int32_t)s.gpr[0]"),
            "CWD": (2, "(s.gpr[2] & ~0xFFFFULL) | (uint16_t)((int16_t)s.gpr[0] >> 15)"),
            "CDQ": (2, "(uint32_t)((int32_t)s.gpr[0] >> 31)"),
            "CQO": (2, "(uint64_t)((int64_t)s.gpr[0] >> 63)")}[m]]

    # ---- SSE: the instruction itself runs on its operands' values (PES_SSE_* in pes_state.hpp), so the result is the CPU's:
    # NaN payloads, the RCPPS and RSQRTPS approximations and the rounding included. Only moves, bitwise logic and the
    # compares that set flags are written as C++. ----
    @staticmethod
    def xmm(op):
        """The register number of a bare xmm operand, else None."""
        o = op.strip().lower()
        return int(o[3:]) if o.startswith("xmm") and "[" not in o else None

    def vec(self, op):
        """__m128i expression of an xmm or memory operand; a 32- or 64-bit memory operand fills the low lanes."""
        x = self.xmm(op)
        if x is not None:
            return "s.v(%d)" % x
        w = self.op_width(op)
        return "PesState::vec%s(%s)" % ("" if w == 128 else w, self.mem_val(op[op.find("["):], w, None))

    def emit_sse(self, mnem, ops):
        m = mnem.upper()
        op = m.lower()
        x = self.xmm(ops[0])
        if m in SSE_OPS or SSE_COMPARE.match(m):
            if x is None:
                return None
            if len(ops) == 2 and is_imm(ops[1]):
                return ["s.setv(%d, PES_SSE_K(\"%s\", s.v(%d), %d));" % (x, op, x, imm_val(ops[1]) & 0xFF)]
            if len(ops) == 3:
                if self.xmm(ops[1]) is None and "[" not in ops[1]:  # PINSRW xmm, r32, imm
                    return ["s.setv(%d, PES_SSE_XGI(\"%s\", s.v(%d), (uint32_t)%s, %d));" % (x, op, x, reg_read(ops[1]), imm_val(ops[2]) & 0xFF)]
                return ["s.setv(%d, PES_SSE_I(\"%s\", s.v(%d), %s, %d));" % (x, op, x, self.vec(ops[1]), imm_val(ops[2]) & 0xFF)]
            return ["s.setv(%d, PES_SSE(\"%s\", s.v(%d), %s));" % (x, op, x, self.vec(ops[1]))]
        if m in SSE_TO_GPR:
            ty = "uint%d_t" % (64 if self.op_width(ops[0]) == 64 else 32)
            if len(ops) == 3:
                return [reg_write(ops[0], "PES_SSE_GI(%s, \"%s\", %s, %d)" % (ty, op, self.vec(ops[1]), imm_val(ops[2]) & 0xFF))]
            return [reg_write(ops[0], "PES_SSE_G(%s, \"%s\", %s)" % (ty, op, self.vec(ops[1])))]
        if m in ("CVTSI2SS", "CVTSI2SD"):
            w = self.op_width(ops[1])
            return ["s.setv(%d, PES_SSE_XG(\"%s%s\", s.v(%d), (uint%d_t)(%s)));" % (x, op, "q" if w == 64 else "l", x, w, self.val_of(ops[1], w))]
        if m in ("COMISS", "UCOMISS", "COMISD", "UCOMISD"):
            return self.do_compare(m, ops)
        if m in ("MOVSS", "MOVSD", "MOVD", "MOVQ"):
            return self.do_movs(m, ops)
        if m in ("MOVHPS", "MOVHPD", "MOVLPS", "MOVLPD"):
            half = 1 if m[3] == "H" else 0
            if x is not None:
                return ["s.xmm[%d][%d] = %s;" % (x, half, self.mem_val(ops[1][ops[1].find("["):], 64, None))]
            return [self.mem_store(ops[0][ops[0].find("["):], "s.xmm[%d][%d]" % (self.xmm(ops[1]), half), 64, None)]
        if m in ("MOVAPS", "MOVUPS", "MOVAPD", "MOVUPD", "MOVDQA", "MOVDQU"):
            if x is not None:
                return ["s.setv(%d, %s);" % (x, self.vec(ops[1]))]
            return ["s.wrv(%s, s.v(%d));" % (self.store_addr(ops[0]), self.xmm(ops[1]))]
        if m in SSE_BITWISE:
            return self.do_bit128(m, ops)
        return None

    def store_addr(self, op):
        """The address expression of a memory destination."""
        mp = parse_mem(op[op.find("[") + 1:op.rfind("]")])
        return "0x%XULL" % mp["absolute"] if mp["absolute"] is not None else self.addr_expr(mp)

    def do_compare(self, m, ops):
        """COMISS, UCOMISS, COMISD, UCOMISD: ZF PF CF from the compare (all three set when either side is a NaN), OF SF cleared."""
        double = m.endswith("SD")
        lane = []
        for op in ops:
            x = self.xmm(op)
            lane.append(("s.x_f%d(%d)" % (64 if double else 32, x)) if x is not None
                        else self.mem_val(op[op.find("["):], 64 if double else 32, "f64" if double else "f32"))
        return ["s.cmp_%s(%s, %s);" % ("sd" if double else "ss", lane[0], lane[1])]

    def do_movs(self, m, ops):
        """MOVSS, MOVSD, MOVD, MOVQ: a load clears the rest of the register, as do MOVD and MOVQ from any source; MOVSS and MOVSD between
        registers keep it."""
        x, y = self.xmm(ops[0]), self.xmm(ops[1])
        w = 32 if m in ("MOVSS", "MOVD") else 64
        if x is None:  # to memory or a general register
            low = "s.xmm[%d][0]" % y
            if "[" in ops[0]:
                return ["s.wr(%s, %s, %d);" % (self.store_addr(ops[0]), low, w // 8)]
            return [reg_write(ops[0], low)]
        if y is not None and m == "MOVSS":
            return ["s.xmm[%d][0] = (s.xmm[%d][0] & 0xFFFFFFFF00000000ULL) | (uint32_t)s.xmm[%d][0];" % (x, x, y)]
        if y is not None and m == "MOVSD":
            return ["s.xmm[%d][0] = s.xmm[%d][0];" % (x, y)]
        value = "s.xmm[%d][0]" % y if y is not None else self.arg(ops[1], w)
        return ["s.xmm[%d][0] = %s; s.xmm[%d][1] = 0;" % (x, value, x)]

    def do_bit128(self, m, ops):
        x, y = self.xmm(ops[0]), self.xmm(ops[1])
        if x is None:
            return None
        if x == y and m in ("XORPS", "XORPD", "PXOR"):
            return ["s.xmm[%d][0] = 0; s.xmm[%d][1] = 0;" % (x, x)]
        op = {"A": "&", "O": "|", "X": "^"}[m.lstrip("P")[0]]
        inv = "~" if "ANDN" in m else ""
        return ["s.setv(%d, (__m128i)(%s(__v2du)s.v(%d) %s (__v2du)%s));" % (x, inv, x, op, self.vec(ops[1]))]

    # ---- branches ----
    def hand_slot(self, addr, to):
        """The statement before a jump out of this body to the packer's address `to`: the return slot goes with it (pes_packed.hpp). A thunk needs none:
        its jump is its first instruction, at that slot."""
        return "pes_packed_slot = _slot; " if is_packed(to) and (is_packed(addr) or addr != self.lines[0][0]) else ""

    def emit_branch(self, mnem, ops, addr, ctx):
        m = mnem.upper()
        if m == "RET":
            drop = imm_val(ops[0]) if ops else 0
            if is_packed(addr):
                # The packer's obfuscated code (.impdata) uses `push target; ... ret` as a jump and as a call (pes_packed.hpp).
                return ["pes_packed_return(s, _slot%s);" % (", %d" % drop if drop else ""), "return;"]
            return (["s.gpr[4] += %d;" % drop] if drop else []) + ["return;"]
        if m == "CALL":
            if not is_imm(ops[0].strip()):
                # A call through a named import slot (import_slots.json) runs the slot's model
                # (import_stubs.json), as the snapshot harness runs it: the export is modelled, not translated.
                model = import_model_lines(ops[0], jump=False, ret=self.return_va())
                if model is not None:
                    return model
                # Indirect call (vtable / register / memory): emit the exact
                # address computation the bytes compute, then look the target
                # up in the generated dispatch table (pes_dispatch.hpp). A
                # target missing from the table fails loudly
                # (PES_DISPATCH_UNTRANSLATED), never silently.
                if "[" in ops[0]:
                    tgt = self.mem_val(ops[0][ops[0].find("["):], 64, None)
                else:
                    tgt = reg_read(ops[0].strip())
                return ["{ uint64_t _t = (uint64_t)(%s); PesDispatch _d = pes_dispatch_lookup(_t);"
                        % tgt,
                        "  if (_d.fn == 0) pes_dispatch_missing(_t);",
                        "  %s _d.fn(s);" % push_return(self.return_va()),
                        "  s.gpr[4] += 8; }"]
            tgt = "0x%X" % imm_val(ops[0])
            stub = (ctx.get("stubs") or {}).get(tgt)
            if stub is not None and stub.get("do") != "unmodellable":
                # Stubbed callee: its modelled effect on the caller (stubs.py),
                # then the call returns, as the harness pops the return.
                return ["s.wr(s.gpr[4] - 8, 0x%XULL, 8);" % self.return_va()] + stub_lines(
                    stub["do"] if self.return_va() not in stub.get("blocks", ()) else "service_gfx_device_block")
            if tgt in self.pilot and tgt not in NATIVE_TARGETS:
                self.siblings.add(tgt)
                fn = "pes_fn_%s" % tgt[2:]
                return ["{ %s %s(s); s.gpr[4] += 8; }" % (push_return(self.return_va()), fn)]
            if tgt in NATIVE_TARGETS:
                # stubs.json native_services: a direct call to a GF-native service goes through the dispatch table, as a computed
                # call does (the committed table routes it to pes_native_<op>; the harness tables have no such entry and abort as before).
                return ["{ PesDispatch _d = pes_dispatch_lookup(%sULL); %s _d.fn(s); "
                        "s.gpr[4] += 8; }" % (tgt, push_return(self.return_va()))]
            return ["/*OUT-OF-SET CALL %s*/ pes_dispatch_missing(0x%X);" % (tgt, imm_val(ops[0]))]
        if m == "JMP":
            o = ops[0].strip()
            told = "pes_packed_jump(_t, _slot); " if is_packed(addr) else ""
            if absolute_slot(o) is not None:
                # JMP through an absolute slot: a named export runs its model, then the function returns. Any other
                # slot (an image function's address, as the snapshot holds it) is a tail jump to the target the slot
                # holds now, looked up in the dispatch table like an indirect CALL; an untranslated target aborts.
                model = import_model_lines(o, jump=True)
                if model is not None:
                    return model + ["return;"]
                tgt_expr = self.mem_val(o[o.find("["):], 64, None)
                return ["{ uint64_t _t = (uint64_t)(%s); PesDispatch _d = pes_dispatch_lookup(_t);" % tgt_expr,
                        "  if (_d.fn == 0) pes_dispatch_missing(_t);",
                        "  %s_d.fn(s); }" % told,
                        "return;"]
            if is_imm(o):
                # In-range target: local goto. Out-of-range target: it is a
                # tail call to a sibling (the pilot set is call-closed);
                # emit a direct call + return, never an undefined goto.
                tgt = "0x%X" % imm_val(o)
                addrs = ctx.get("addrs", set())
                if not addrs or imm_val(o) in addrs:
                    return ["goto L_%X;" % imm_val(o)]
                stub = (ctx.get("stubs") or {}).get(tgt)
                if stub is not None and stub.get("do") != "unmodellable":
                    return stub_lines(stub["do"]) + ["return;"]
                if tgt in self.pilot:
                    self.siblings.add(tgt)
                    return ["{ %spes_fn_%s(s); return; }" % (self.hand_slot(addr, imm_val(o)), tgt[2:])]
                # Never a silent return: the caller would see a normal return where PES jumped into code the layer
                # does not hold. The closure walk (driver.runnable_extra) pulls such targets in; one that remains
                # aborts naming the VA when reached, and gen_translated.silent_tail_sites refuses it at generation.
                # (The `return;` stays a separate line: it is the basic-block terminator flow.py reads.)
                return ["/*OUT-OF-RANGE JMP %s*/ %spes_dispatch_missing(%s);" % (tgt, self.hand_slot(addr, imm_val(o)), tgt), "return;"]
            # JMP reg: switch dispatch (resolved in prepass) or tailjump
            info = ctx.get("jmpreg", {}).get(addr)
            if info and info.get("table") is not None:
                tva = info["table"]
                words = info["words"]
                self.tables[tva] = {"words": words,
                                    "base": info["base"]}
                # Dispatch on the TABLE ENTRY, not the index: the table load overwrites the index register, so at
                # JMP time the register holds base + table[idx]. Its entry is that register minus base; each distinct
                # entry that is a local label becomes a case. Any other entry falls to default.
                lines = ["{ uint32_t _i = (uint32_t)(%s - 0x%XULL); switch (_i) {"
                         % (reg_read(ops[0]), info["base"])]
                for w in sorted(set(words)):
                    tgt = info["base"] + w
                    if tgt in self.labels:
                        lines.append("  case %uU: goto L_%X;" % (w, tgt))
                lines.append("  default: goto L_%X;" % info["default"] if info["default"] is not None else
                             "  default: pes_dispatch_missing(0x%XULL + _i); return;" % info["base"])
                lines.append("  } }")
                return lines
            tgt = info.get("tail") if info else None
            if tgt:
                fn = "pes_fn_%s" % tgt[2:]
                return ["{ %s(s); return; }" % fn]
            if "[" in o:
                # JMP through memory (a vtable tail call: `pop rbx ; jmp qword ptr [rax + 0x98]` in 0x1408550A0): a tail
                # jump to the target the memory holds now, looked up in the dispatch table like an indirect CALL; an
                # untranslated target aborts. The return address stays the caller's.
                tgt_expr = self.mem_val(o[o.find("["):], 64, None)
                if info and info.get("own"):  # a table of pointers that holds labels of this body
                    return (["{ uint64_t _t = (uint64_t)(%s); switch (_t) {" % tgt_expr]
                            + ["  case 0x%XULL: goto L_%X;" % (t, t) for t in info["own"]]
                            + ["  default: { PesDispatch _d = pes_dispatch_lookup(_t);",
                               "    if (_d.fn == 0) pes_dispatch_missing(_t);",
                               "    %s_d.fn(s); } return;" % told,
                               "  } }"])
                return ["{ uint64_t _t = (uint64_t)(%s); PesDispatch _d = pes_dispatch_lookup(_t);" % tgt_expr,
                        "  if (_d.fn == 0) pes_dispatch_missing(_t);",
                        "  %s_d.fn(s); }" % told,
                        "return;"]
            # JMP reg with no table: a tail call through a pointer the code loaded or was given (`mov rax,[p]; test rax,rax; je; jmp rax`,
            # 0x140E372B0), dispatched like the memory form. A switch the prepass could not resolve lands here too, marked: its target is
            # a case of this body, which the table does not hold, so it aborts naming the VA, never a silent return (the silent return
            # hid a switch dispatch in 141F5F330 until lockstep found it).
            mark = "/* UNRESOLVED JMP %s */ " % o if info is None or info.get("switch") else ""
            return ["{ %suint64_t _t = (uint64_t)(%s); PesDispatch _d = pes_dispatch_lookup(_t);" % (mark, reg_read(o)),
                    "  if (_d.fn == 0) pes_dispatch_missing(_t);",
                    "  %s_d.fn(s); }" % told,
                    "return;"]
        if m == "LOOP":
            # LOOP rel8 (64-bit mode): RCX counts down, and the jump is taken while RCX != 0; flags are untouched.
            tgt = imm_val(ops[0])
            if ctx.get("addrs") and tgt not in ctx["addrs"]:
                return ["__builtin_trap(); /* LOOP target is not an instruction of this body */"]
            return ["s.gpr[1] -= 1; if (s.gpr[1] != 0) goto L_%X;" % tgt]
        if m == "JRCXZ":
            # JRCXZ rel8: taken when RCX == 0 (64-bit address size); flags are untouched, RCX is not decremented.
            tgt = imm_val(ops[0])
            if ctx.get("addrs") and tgt not in ctx["addrs"]:
                return ["__builtin_trap(); /* JRCXZ target is not an instruction of this body */"]
            return ["if (s.gpr[1] == 0) goto L_%X;" % tgt]
        cc = cc_of(m)
        if cc:
            tgt = imm_val(ops[0])
            if ctx.get("addrs") and tgt not in ctx["addrs"]:
                # No label exists for a target outside the decoded body, so it is a conditional tail call to another
                # function (`jnz 0x1423D43D0` in 0x141EAE0F0), the Jcc form of the unconditional JMP above: taken, it
                # calls the sibling and returns; a stubbed target runs its model; any other target is the loud abort
                # naming the VA (the JCC marker is what snapdiff's closure walk reads; it is no TAIL_GAP refusal, since
                # a bounded closure leaves targets no replay entered as aborts).
                t = "0x%X" % tgt
                stub = (ctx.get("stubs") or {}).get(t)
                if stub is not None and stub.get("do") != "unmodellable":
                    return ["if (s.cond(\"%s\")) { %s return; }" % (cc, " ".join(stub_lines(stub["do"])))]
                if t in self.pilot:
                    self.siblings.add(t)
                    return ["if (s.cond(\"%s\")) { %spes_fn_%s(s); return; }" % (cc, self.hand_slot(addr, tgt), t[2:])]
                return ["if (s.cond(\"%s\")) { /*OUT-OF-RANGE JCC %s*/ %spes_dispatch_missing(%s); return; }" % (cc, t, self.hand_slot(addr, tgt), t)]
            return ["if (s.cond(\"%s\")) goto L_%X;" % (cc, tgt)]
        return None

    def emit_set_cmov(self, mnem, ops):
        m = mnem.upper()
        if m.startswith("SET"):
            cc = cc_of(m)
            d = ops[0].strip().lower()
            e = "(s.cond(\"%s\") ? 1ULL : 0ULL)" % cc
            if d in GPR or d in SUB:
                return [reg_write(d, e)]
            return [self.mem_store(d[d.find("["):], e, 8, None)]
        if m.startswith("CMOV"):
            cc = cc_of(m)
            d = ops[0]
            w = 64 if d.strip().lower() in GPR else SUB.get(
                d.strip().lower(), (None, 32, 0))[1]
            sv = self.val_of(ops[1], w)
            dv = self.val_of(d, w)
            e = "((s.cond(\"%s\")) ? (uint64_t)(%s) : (uint64_t)(%s))" % (
                cc, sv, dv)
            return [reg_write(d, e)]
        return None


def split_ops(s):
    if not s.strip():
        return []
    parts, depth, cur = [], 0, ""
    for ch in s:
        if ch == "[":
            depth += 1
        elif ch == "]":
            depth -= 1
        if ch == "," and depth == 0:
            parts.append(cur.strip())
            cur = ""
        else:
            cur += ch
    parts.append(cur.strip())
    # A segment prefix sits outside the brackets in the disassembly ("gs:[0x58]"); callers take the operand from its
    # "[" on, so the prefix moves inside: "[gs:0x58]". parse_mem reads it there.
    return [p.replace("gs:[", "[gs:") for p in parts]


def parse_lines(text):
    out = []
    for l in text.splitlines():
        l = l.strip()
        m = re.match(r"^([0-9a-f]+):\s*([A-Z0-9]+)\s*(.*)$", l)
        if m:
            out.append((int(m.group(1), 16), m.group(2),
                        split_ops(m.group(3))))
    return out


# One Pdata per thread. A Pdata holds one file object (its read is a seek then a read), one capstone handle (not
# thread-safe) and lazily filled memo dicts: shared by the driver's worker threads, a read returned another address's
# bytes and a jump target became mid-instruction (test_pdata_threads.py). The thread-local cache keeps each thread alone.
_PDATA = threading.local()


def pdata_of(image_path):
    """The image's Pdata for the calling thread (cached): the one source of function extents (pdata.py)."""
    from pdata import Pdata
    cache = _PDATA.__dict__.setdefault("by_image", {})
    if image_path not in cache:
        cache[image_path] = Pdata(pes_image.Image(image_path))  # kept open: decode reads the image
    return cache[image_path]


def decoded(image_path, va, label=None):
    """pdata.Pdata.decode of the function at va; the last one is kept (a function's lines and its falls are asked for in turn)."""
    from capstone import Cs, CS_ARCH_X86, CS_MODE_64
    key = (image_path, va, label)
    if getattr(_PDATA, "last", (None,))[0] != key:
        md = Cs(CS_ARCH_X86, CS_MODE_64)
        md.detail = False
        _PDATA.last = (key, pdata_of(image_path).decode(md, va, label) or [])
    return _PDATA.last[1]


def capstone_decode(image_path, va, label=None):
    """The instructions of the function at va: its .pdata range plus the chunks chained to it, or a leaf's bytes to
    the next .pdata start (pdata.Pdata.decode, label included). Empty if va is not a function boundary."""
    return [(i.address, i.mnemonic.upper(), split_ops(i.op_str)) for i in decoded(image_path, va, label)]


# The line with_falls adds after an instruction has that instruction's address plus this: no address of any image.
FALL_LINE = 1 << 48


def with_falls(lines, falls):
    """lines with a jump after every instruction whose next one is not the next line (pdata.falls): the C++ would run on into whatever
    line comes next. After a call or padding that is a trap: the call does not return, and nothing runs the padding."""
    if not falls:
        return lines
    held, out = {a for a, _, _ in lines}, []
    for a, m, ops in lines:
        out.append((a, m, ops))
        to = falls.get(a)
        if to is not None:
            out.append((a + FALL_LINE, "INT3", []) if to not in held and m in ("CALL", "NOP") else (a + FALL_LINE, "JMP", ["0x%x" % to]))
    return out


def body_holding(image_path, va):
    """capstone_decode of the function that holds va past its entry: a jump into the middle of a body (a 64-bit jump table, a
    jump across the chunks of a split function). [] if va is no instruction of one."""
    start = pdata_of(image_path).containing(va)
    lines = capstone_decode(image_path, start, va) if start and start != va else []
    return lines if any(a == va for a, _, _ in lines) else []


def rip_operand(op, next_addr):
    """op with its [rip + disp] as the absolute [0x..] VA; next_addr is the address after the instruction."""
    m = re.search(r"rip\s*([+-])\s*(0x[0-9a-f]+|\d+)", op.lower())
    if not m:
        return op
    tgt = next_addr + (-1 if m.group(1) == "-" else 1) * int(m.group(2), 0)
    op = re.sub(r"\[rip\s*[+-]\s*[^]]+\]", "[0x%X]" % tgt, op, flags=re.I)
    return re.sub(r"\brip\b", "0x%X" % next_addr, op, flags=re.I)


MAX_INSTRUCTION = 15  # bytes, the longest an x86 instruction may be


def resolve_rip(lines, image_path, va):
    """Rewrite [rip + disp] operands to absolute [0x..] VAs.

    The bridge prints absolute VAs but capstone prints RIP-relative form.
    Resolved with capstone's own instruction sizes: target = next_addr +
    disp. Only touches operands mentioning rip; bridge text is unchanged.
    """
    if not any("rip" in (op.lower()) for _, _, ops in lines for op in ops):
        return lines
    from capstone import Cs, CS_ARCH_X86, CS_MODE_64
    from pdata import MAX_FN
    img = Image(image_path)
    p = pdata_of(image_path)
    md = Cs(CS_ARCH_X86, CS_MODE_64)
    md.detail = True
    sizes = {}
    # Every rip-relative insn needs its size, including ones past an early RET that capstone_decode keeps: a linear
    # pass over each range of the function's extent (never past it), then the decode's own sizes win.
    for b, e in p.ranges_of(va) or [(va, va + MAX_FN)]:
        for ins in md.disasm(bytes(img.read(b, min(e - b, MAX_FN))), b):
            sizes[ins.address] = ins.size
    for ins in p.decode(md, va) or []:
        sizes[ins.address] = ins.size
    fixed = []
    for addr, mnem, ops in lines:
        size = sizes.get(addr, 0)
        if not size and any("rip" in op.lower() for op in ops):  # packed code: the pass above was out of step there
            size = next(md.disasm(bytes(img.read(addr, MAX_INSTRUCTION)), addr)).size
        fixed.append((addr, mnem, [rip_operand(op, addr + size) for op in ops] if size else list(ops)))
    return fixed


def prepass(lines, img):
    """Labels = in-range branch targets; JMP-reg resolution.

    Switch pattern (all 9 in the set):
      LEA base,[0x140000000]; CMP idx,N; JA default;
      MOV r,[base + idx*4 + disp]; ADD r,base; JMP r
    Resolved by backward scan from each JMP reg. Anything else is a
    tailjump to an in-set VA (recorded; the caller fills the target).
    """
    addrs = {a for a, _, _ in lines}
    byaddr = {a: (mn, ops) for a, mn, ops in lines}
    order = [a for a, _, _ in lines]
    pos = {a: i for i, a in enumerate(order)}
    labels = set()
    jmpreg = {}
    for addr, mnem, ops in lines:
        m = mnem.upper()
        if m in CCMAP and ops and is_imm(ops[0]):
            t = imm_val(ops[0])
            if t in addrs:
                labels.add(t)
        elif m == "JMP" and ops and is_imm(ops[0].strip()):
            t = imm_val(ops[0])
            if t in addrs:
                labels.add(t)
        elif m in ("LOOP", "JRCXZ") and ops and is_imm(ops[0]):
            t = imm_val(ops[0])
            if t in addrs:
                labels.add(t)
    for addr, mnem, ops in lines:
        if mnem.upper() != "JMP" or not ops or is_imm(ops[0].strip()):
            continue
        r = PARENT.get(ops[0].strip().lower(),
                       ops[0].strip().lower())
        i = pos[addr]
        base = None
        tdisp = None
        count = None
        default = None
        same = lambda o: PARENT.get(o.strip().lower(),
                                   o.strip().lower()) == r
        for j in range(i - 1, max(-1, i - 12), -1):
            mn2, ops2 = byaddr[order[j]]
            if mn2.upper() == "ADD" and len(ops2) == 2 and \
                    same(ops2[0]):
                base = ops2[1].strip().lower()
                break
        for j in range(i - 1, max(-1, i - 12), -1):
            mn2, ops2 = byaddr[order[j]]
            if mn2.upper() == "MOV" and len(ops2) == 2 and \
                    same(ops2[0]) and "[" in ops2[1]:
                inner = ops2[1][ops2[1].find("[") + 1:ops2[1].rfind("]")]
                mp = parse_mem(inner)
                if mp and mp["scale"] == 4 and mp["index"] is not None:
                    tdisp = mp["disp"]
                    break
        baseva = None
        basep = PARENT.get(base, base) if base is not None else None
        # The base is the nearest write to its register, however far back: a switch's `lea base,[image]` can sit past
        # any fixed window. 141F5F330 -> 141F5FC00: the LEA is 21 instructions above its JMP, the old window was 20, so
        # the JMP went UNRESOLVED and the translation returned where PES dispatched to a case.
        for j in range(i - 1, -1, -1):
            mn2, ops2 = byaddr[order[j]]
            if basep is None or mn2.upper() in ("CMP", "TEST") or not ops2 or \
                    PARENT.get(ops2[0].strip().lower(), ops2[0].strip().lower()) != basep:
                continue
            if mn2.upper() == "LEA" and len(ops2) == 2 and "[" in ops2[1]:
                inner = ops2[1][ops2[1].find("[") + 1:ops2[1].rfind("]")]
                mp = parse_mem(inner)
                if mp and mp["absolute"] is not None:
                    baseva = mp["absolute"]
            break
        # The nearest write above can belong to another path (0x142399F40: `movsxd r8, edx` in a block that jumps away). The compiler's
        # tables are all relative to the image base: that is the base then, when every entry it gives is an instruction of this body.
        guessed = baseva is None and basep is not None and tdisp is not None and pdata.HEADER_BYTES <= tdisp < img.size
        if guessed:
            baseva = BASE
        # 48: a second switch under the same bounds check sits past 20 instructions (FUN_141B16140's second JMP rcx).
        for j in range(i - 1, max(-1, i - 48), -1):
            mn2, ops2 = byaddr[order[j]]
            if mn2.upper() == "JA" and ops2 and is_imm(ops2[0]):
                default = imm_val(ops2[0])
                if j - 1 >= 0:
                    mn3, ops3 = byaddr[order[j - 1]]
                    bound = ops3[1].strip().lower() if len(ops3) == 2 else ""
                    if mn3.upper() == "CMP" and len(ops3) == 2 and is_imm(ops3[1]):
                        count = imm_val(ops3[1]) + 1
                    elif mn3.upper() == "CMP" and PARENT.get(bound) is not None:
                        # The bound sits in a register the code loaded with an immediate just before (`mov ebx, 7; cmp r8d, ebx`,
                        # 1404B8290): the count is that immediate + 1. Any other writer of the register leaves count unknown.
                        for k in range(j - 2, max(-1, j - 12), -1):
                            mn4, ops4 = byaddr[order[k]]
                            if not ops4 or PARENT.get(ops4[0].strip().lower()) != PARENT.get(bound):
                                continue
                            if mn4.upper() == "MOV" and len(ops4) == 2 and is_imm(ops4[1]):
                                count = imm_val(ops4[1]) + 1
                            break
                break
        if baseva is not None and tdisp is not None and count is None:
            count = pdata.table_run(lambda k: img.read(baseva + tdisp + 4 * k, 4) if tdisp + 4 * k + 4 <= img.size else b"",
                                    lambda w: baseva + w in addrs)
            default = None  # a `ja` that is not this table's
        if baseva is not None and tdisp is not None and count:
            tva = baseva + tdisp
            # Two-level dispatch (only 140A40050 in the set): a byte map
            # [base + idx] feeds the dword table index (MOVZX/MOVSX with a
            # scale-1 index). When present, the dword table has
            # max(bytemap)+1 entries, not the CMP guard count (the guard
            # bounds the byte map; over-reading the dword table pulls in
            # code bytes that occasionally land in-range by accident).
            bmap = None
            for j in range(i - 1, max(-1, i - 16), -1):
                mn2, ops2 = byaddr[order[j]]
                if mn2.upper() in ("MOVZX", "MOVSX", "MOVSXD") and \
                        len(ops2) == 2 and "[" in ops2[1]:
                    inner = ops2[1][ops2[1].find("[") + 1:
                                    ops2[1].rfind("]")]
                    mp = parse_mem(inner)
                    # The byte map is [table base + idx]: its base register must be the one the LEA loaded,
                    # else an unrelated scale-1 load (e.g. [rcx+rax-1]) reads as a map below the image.
                    if mp and mp["base"] is not None and mp["index"] is not None and \
                            mp["scale"] == 1 and \
                            mp["absolute"] is None and default is not None and \
                            basep in [PARENT.get(mp[k].lower(), mp[k].lower()) for k in ("base", "index")]:
                        bmap = baseva + mp["disp"]
                        break
            # The windows the switch itself reads (byte map, dword table): the loads that feed the JMP register are baked
            # (Emitter.bake_ro) even where no guard walk finds the index bound (CDQE; an index that is a byte-map value),
            # else the GF runtime, which has no image view, reads 0 and every case falls to default.
            if bmap is not None:
                braw = img.read(bmap, count)
                bvals = list(struct.unpack("<%dB" % count, braw))
                n2 = max(bvals) + 1
                raw = img.read(tva, n2 * 4)
                words = list(struct.unpack("<%dI" % n2, raw))
                tabs = {bmap: count, tva: n2 * 4}
            else:
                raw = img.read(tva, count * 4)
                words = list(struct.unpack("<%dI" % count, raw))
                tabs = {tva: count * 4}
            if guessed and not all(baseva + w in addrs for w in words):
                jmpreg[addr] = {"table": None, "tail": None, "switch": True}
                continue
            jmpreg[addr] = {"table": tva, "words": words, "base": baseva,
                            "default": default, "tabs": tabs}
            for w in words:
                if baseva + w in addrs:
                    labels.add(baseva + w)
            if default in addrs:
                labels.add(default)
        else:
            jmpreg[addr] = {"table": None, "tail": None, "switch": tdisp is not None}
        own = own_table_labels(ops[0], addrs, img, [byaddr[a] for a in order[max(0, i - 12):i]]) if "[" in ops[0] else ()
        if own:
            labels |= own
            jmpreg[addr] = {"table": None, "tail": None, "switch": False, "own": sorted(own)}
    return labels, jmpreg


def own_table_labels(operand, addrs, img, before=()):
    """The labels of this body in the table of 64-bit code pointers that `jmp qword ptr [image + idx*8 + table]` (1400397B7) or
    `lea base, [table]; jmp qword ptr [base + idx*8]` (14012AEF5; the lea is among the lines `before`) reads. The table is read to the
    first entry that is no code: an entry past the guard's count is a case no index reaches."""
    mp = parse_mem(operand[operand.find("[") + 1:operand.rfind("]")])
    if not mp or mp["scale"] != 8 or mp["index"] is None or mp["base"] is None:
        return set()
    table = mp["disp"]
    if table < CODE_BYTES:
        base = PARENT.get(mp["base"].lower(), mp["base"].lower())
        for m, ops in reversed(before):
            if ops and PARENT.get(ops[0].strip().lower()) == base:
                loaded = parse_mem(ops[1][ops[1].find("[") + 1:ops[1].rfind("]")]) if m.upper() == "LEA" else None
                table += loaded["absolute"] - BASE if loaded and loaded["absolute"] else 0
                break
    if not CODE_BYTES <= table < img.size:
        return set()
    own, at = set(), BASE + table
    while True:
        entry = int.from_bytes(img.read(at, 8), "little")
        if not BASE < entry < BASE + CODE_BYTES:
            return own
        if entry in addrs:
            own.add(entry)
        at += 8

def stub_lines(do):
    """C++ for one stubbed callee's modelled effect (names: stubs.py DO)."""
    if do == "sqrt_xmm0":
        return ["s.set_x_f32(0, pes_model_sqrtf(s.x_f32(0)));"]
    if do == "logf_xmm0":
        return ["s.set_x_f32(0, pes_model_logf(s.x_f32(0)));"]
    if do == "powf_xmm0":
        return ["s.set_x_f32(0, pes_model_powf(s.x_f32(0), s.x_f32(1)));"]
    if do == "isnan_xmm0":
        return ["s.gpr[0] = (uint64_t)pes_model_isnan(s.x_f64(0));"]
    if do == "floorf_xmm0":
        return ["s.set_x_f32(0, pes_model_floorf(s.x_f32(0)));"]
    if do in ("sinf_xmm0", "cosf_xmm0", "tanf_xmm0", "asinf_xmm0", "atanf_xmm0", "acosf_xmm0"):
        return ["s.set_x_f32(0, pes_model_%s(s.x_f32(0)));" % do[:-5]]
    if do == "atan2f_xmm0":
        return ["s.set_x_f32(0, pes_model_atan2f(s.x_f32(0), s.x_f32(1)));"]
    if do == "release_ok":
        # heap-boundary: the pool's region release answers 0 (rax); the callers branch on it (stubs.json, run.py mirror).
        return ["s.gpr[0] = 0ULL;"]
    if do == "noop":
        return ["/* stub: engine-noop, no effect on the success path */"]
    if do == "abort":
        # Tamper trap: reaching it aborts, exactly as the harness errors.
        return ["abort();"]
    if do.startswith("service_"):
        # A GF service (stubs.py SERVICE_DOS): GF's implementation answers the call over the same registers and stack.
        return ["pes_service_%s(s);" % do[len("service_"):]]
    raise ValueError("stub_lines: no model for %r" % (do,))


# Instructions with no architectural effect on the state a translated function carries (cache hint, spin-loop hint).
IGNORED_MNEMONICS = ("PREFETCHT0", "PREFETCHT1", "PREFETCHT2", "PREFETCHNTA", "PREFETCHW", "PAUSE")


def loud_unhandled(line):
    """A mnemonic xlate has no semantics for was a silent no-op (`/*UNHANDLED m*/(void)0;`): the registry find of the
    FixDemo camera constructor hashed its key with PMOVSXBD/PMULLD, both unhandled, got a wrong hash and missed (ProcCamera3).
    Now it traps when executed, and gen_translated refuses a layer that still holds the `/*UNHANDLED` marker. Only the
    hint instructions of IGNORED_MNEMONICS stay no-ops (marked IGNORED, not UNHANDLED)."""
    if "/*UNHANDLED" not in line or not line.rstrip().endswith("(void)0;"):
        return line
    name = line.split("/*UNHANDLED", 1)[1].replace("-VEC", "").split()[0]
    if name in IGNORED_MNEMONICS:
        return line.replace("/*UNHANDLED", "/*IGNORED")
    return line.rstrip()[:-len("(void)0;")] + "__builtin_trap();"


SEGMENT_REGISTERS = frozenset(("cs", "ds", "es", "fs", "gs", "ss"))


def emit_function(em, va, lines, labels, jmpreg, pilot, stubs=None):
    addrs = {a for a, _, _ in lines}
    ctx = {"jmpreg": jmpreg, "addrs": addrs, "stubs": stubs or {}}
    trace_pc = bool(os.environ.get("GF_XLATE_TRACE"))  # lockstep: one GF_TRACE_PC per instruction (snapdiff build only)
    body = []
    em.lines, em.labels, em.guards = lines, labels, find_guards(lines)
    em.texts = []  # the C++ of each instruction (regsets.py)
    for info in jmpreg.values():
        em.sw_tabs.update(info.get("tabs", {}))
    em.defs = reaching_defs(lines, jmpreg)
    if len(lines) > 1 and not trace_pc:  # one instruction alone (insn_check.py) and a lockstep trace show every flag
        packed = any(lo <= lines[0][0] < hi for lo, hi in COMPUTED_RET_RANGES)
        em.live = live_flags(lines, jmpreg, ALL_FLAGS if packed else 0)
    for idx, (addr, mnem, ops) in enumerate(lines):
        em.cur = idx
        if addr in labels:
            body.append("L_%X:;" % addr)
        if trace_pc:
            body.append("GF_TRACE_PC(0x%X, s);" % addr)
        m = mnem.upper()
        if m.startswith("LOCK "):
            m = m[5:]  # single-threaded harness: LOCK changes atomicity only
        out = None
        if SEGMENT_REGISTERS.intersection(ops):
            pass  # data behind one of the packer's hidden rets: PES's code moves no segment register. A trap, below
        elif m in ("MOV", "MOVABS", "MOVSX", "MOVSXD", "MOVZX", "LEA", "XCHG", "ADD",
                 "SUB", "CMP", "TEST", "AND", "OR", "XOR", "ADC", "SBB",
                 "INC", "DEC", "NEG", "NOT", "SHL", "SHR", "SAR", "IMUL",
                 "ROR", "ROL", "XADD", "CMPXCHG", "BSF", "BSR", "BSWAP",
                 "MUL", "BT", "BTC", "BTR", "BTS", "CDQE", "CDQ", "CQO",
                 "CWD", "CBW", "CWDE", "PUSH", "POP", "LEAVE", "NOP", "SHLD", "SHRD", "RCL", "RCR", "PUSHFQ", "POPFQ", "STC", "CLC", "CMC"):
            out = em.emit_alu(m, ops)
        elif m in SSE_TO_GPR or ((m in SSE_OPS or m in SSE_BITWISE or m in SSE_MOVES or SSE_COMPARE.match(m)) and
                                 any(em.xmm(o) is not None for o in ops)):  # a MOVSD of two memory operands is the string instruction
            out = em.emit_sse(m, ops)
        elif m.startswith("REP ") and m[4:] in ("STOSB", "STOSW", "STOSD", "STOSQ",
                                                  "MOVSB", "MOVSW", "MOVSD", "MOVSQ"):
            out = em.do_string(m[4:], rep=True)
        elif re.fullmatch(r"(REPN?E )?(SCAS|CMPS)[BWDQ]", m) and not any(em.xmm(o) is not None for o in ops) and not any(":" in o for o in ops):
            out = em.do_string_compare(m.split()[-1], {"REPNE": True, "REPE": False}.get(m.split()[0]))
        elif m in ("STOSB", "STOSW", "STOSD", "STOSQ", "MOVSB", "MOVSW", "MOVSD", "MOVSQ", "LODSB", "LODSW", "LODSD", "LODSQ") and \
                not any(":" in o for o in ops):  # a segment override on one is decode noise: Windows x64 code has none
            out = em.do_string(m, rep=False)
        elif m == "INT3" or (m == "INT" and ops == ["0x29"]):
            # A trap: the harness stops (and excludes) any case that reaches one, so reaching it here is a loud abort.
            # INT 0x29 is __fastfail: PES's process ends there too.
            out = ["__builtin_trap();"]
        elif m == "CPUID":
            # This machine's answer, which is PES's on it: it branches on the SSE3 bit of leaf 1 (1422D248C, for MXCSR's DAZ).
            out = ["{ unsigned _a, _b, _c, _d; __cpuid_count((uint32_t)s.gpr[0], (uint32_t)s.gpr[1], _a, _b, _c, _d);"
                   " s.gpr[0] = _a; s.gpr[3] = _b; s.gpr[1] = _c; s.gpr[2] = _d; }"]
        elif m == "RDTSC":
            out = ["{ uint64_t _t = __builtin_ia32_rdtsc(); s.gpr[0] = (uint32_t)_t; s.gpr[2] = _t >> 32; }"]
        elif m == "RDTSCP":
            out = ["{ unsigned _c; uint64_t _t = __builtin_ia32_rdtscp(&_c); s.gpr[0] = (uint32_t)_t; s.gpr[2] = _t >> 32; s.gpr[1] = _c; }"]
        elif m == "STMXCSR":
            # The thread's own MXCSR: the translated float code runs under it, as PES's does.
            out = [em.mem_store(ops[0], "_mm_getcsr()", 32, None)]
        elif m in ("FXSAVE", "FXRSTOR"):
            # The packer's check saves the whole state around itself. The x87 half of the area holds nothing the layer keeps.
            out = ["{ const uint64_t _p = %s;" % em.addr_expr(parse_mem(ops[0][ops[0].find("[") + 1:ops[0].rfind("]")]))]
            if m == "FXSAVE":
                out += ["  for (int _i = 0; _i < 0x200; _i += 8) s.wr(_p + _i, 0, 8);", "  s.wr(_p + 0x18, _mm_getcsr(), 4);",
                        "  for (int _i = 0; _i < 32; ++_i) s.wr(_p + 0xA0 + 8 * _i, s.xmm[_i / 2][_i % 2], 8); }"]
            else:
                out += ["  _mm_setcsr((uint32_t)s.rd(_p + 0x18, 4));",
                        "  for (int _i = 0; _i < 32; ++_i) s.xmm[_i / 2][_i % 2] = s.rd(_p + 0xA0 + 8 * _i, 8); }"]
        elif m == "LDMXCSR":
            out = ["_mm_setcsr((uint32_t)(%s));" % em.mem_val(ops[0], 32, None)]
        elif m in ("DIV", "IDIV"):
            out = em.do_div(m, ops)
        elif m in CCMAP or m in ("RET", "CALL", "JMP", "LOOP", "JRCXZ"):
            out = em.emit_branch(m, ops, addr, ctx)
        elif m.startswith("SET") or m.startswith("CMOV"):
            out = em.emit_set_cmov(m, ops)
        if out is None:
            out = ["/*UNHANDLED %s %s*/(void)0;" % (m, ", ".join(ops))]
        body.extend(loud_unhandled(l) for l in out)
        em.texts.append("\n".join(out))
    if len(lines) > 1 and lines[-1][1].upper() not in ("RET", "JMP", "INT3", "UD2"):
        # Code that runs off the decoded body: PES continues in an entry the decode does not hold, or a call never returns. Returning
        # here would leave the caller's stack pointer in the callee's frame (0x140023B40, before pdata joined its epilogue).
        body.append("__builtin_trap();")
    return body


def const_decls(em):
    decls = []
    for (va, n), blob in sorted(em.consts.items()):
        vals = struct.unpack("<%dI" % (len(blob) // 4), blob[:len(blob) // 4 * 4])
        decls.append("// image constant @ 0x%X (%d bytes)" % (va, n))
        if n == 4:
            f = struct.unpack("<f", blob)[0]
            decls.append("static constexpr uint32_t k_c%X_w = 0x%08XU;" % (va, vals[0]))
            decls.append("static constexpr float k_c%X_f = %s;" % (va, ("%af; // %r" % (f, f)) if __import__("math").isfinite(f)
                                                                   else "__builtin_bit_cast(float, 0x%08XU); // non-finite" % vals[0]))
        elif n == 8:
            decls.append("static constexpr uint64_t k_c%X_q = 0x%016XULL;" % (va, struct.unpack("<Q", blob)[0]))
            # Non-finite doubles (%a renders nan/inf, invalid C++): always
            # reference through the bits. Finite doubles keep a literal too.
            import math as _math
            if _math.isfinite(struct.unpack("<d", blob)[0]):
                decls.append("static constexpr double k_c%X_d = %a; // %r" % (va, struct.unpack("<d", blob)[0], struct.unpack("<d", blob)[0]))
        elif n == 16:
            decls.append("static constexpr unsigned __int128 k_c%X = ((unsigned __int128)0x%016XULL << 64) | 0x%016XULL;" % (va, struct.unpack("<Q", blob[8:])[0], struct.unpack("<Q", blob[:8])[0]))
        else:
            decls.append("static constexpr uint8_t k_c%X[%d] = {%s};" % (va, n, ", ".join("0x%02X" % b for b in blob)))
            if n % 4 == 0:
                decls.append("static constexpr uint32_t k_c%X_w = 0x%08XU;" % (va, vals[0]))
                f = struct.unpack("<f", blob[:4])[0]
                decls.append("static constexpr float k_c%X_f = %s;" % (va, ("%af; // %r" % (f, f)) if __import__("math").isfinite(f)
                                                                       else "__builtin_bit_cast(float, 0x%08XU); // non-finite" % vals[0]))
            if n % 4 == 2:
                decls.append("static constexpr uint16_t k_c%X_h = 0x%04XU;" % (va, struct.unpack("<H", blob[:2])[0]))
            if n % 2 == 1:
                decls.append("static constexpr uint8_t k_c%X_b = 0x%02XU;" % (va, blob[0]))
    return decls


def ro_decls(em):
    """Baked read-only image windows: build-time bytes of PES's image."""
    decls = []
    for (start, span), blob in sorted(em.ro_tabs.items()):
        decls.append("// image window @ 0x%X (%d bytes, read-only)"
                     % (start, span))
        decls.append("static constexpr uint8_t k_t%X_%X[%d] = {%s};" % (
            start, span, span, ", ".join("0x%02X" % b for b in blob)))
    return decls


# A call of anything that takes the machine's state, in the generated text.
STATE_CALL = re.compile(r"(?<![\w.])(pes_\w+|_d\.fn)\(s(?=[,)])")


def with_local_registers(body):
    """The body of a function whose registers and flags are its own locals (pes_regs.hpp): the same statements on a PesRegs named `s`,
    which lends the state to every call of something that takes it."""
    return (["  PesRegs regs(s);", "  {", "  PesRegs& s = regs;"] + [STATE_CALL.sub(r"\1(s.lend()", line) for line in body] + ["  }"])


def translate_one(image_path, asm_text, va, pilot, capstone_fallback=True,
                  stubs=None, locals_form=False):
    img = Image(image_path)
    lines = parse_lines(asm_text)
    v = va if isinstance(va, int) else int(va, 16)
    start = v  # the function the decoded body belongs to
    label = None  # v, where the walk from the function's first byte does not come to it
    if not lines and capstone_fallback:
        lines = capstone_decode(image_path, v)
        if not lines:
            lines, start = body_holding(image_path, v), pdata_of(image_path).containing(v)
            label = v
        elif not any(a == v for a, _, _ in lines):  # a second entry behind a ret (14016D490)
            label = v
            lines = capstone_decode(image_path, v, v)
    if not lines:
        return None, ["// EMPTY: no instructions at %s" % va]
    lines = resolve_rip(lines, image_path, start)
    if capstone_fallback and not asm_text:
        import pdata
        lines = with_falls(lines, pdata.falls(decoded(image_path, start, label)))
    labels, jmpreg = prepass(lines, img)
    # The body is emitted in address order: an entry that is not its lowest address (a chunk below the function, a label) is
    # jumped to (1440D2670's switch table is a chained chunk below it, so the body began with the table's bytes).
    enter = lines[0][0] != v
    if enter:
        labels.add(v)
    em = Emitter(img, va, pilot)
    body = emit_function(em, va, lines, labels, jmpreg, pilot, stubs)
    if enter:
        body.insert(0, "goto L_%X;" % v)
    LIVE_RO[va] = em.live_ro
    if locals_form:  # what a call to this function and its own calls have to move; the packer's code is not bound to be read this way
        entry_at = next((i for i, (a, _, _) in enumerate(lines) if a == v), 0)
        rows = None if is_packed(v) else regsets.facts(lines, em.texts, jmpreg, lambda o: imm_val(o) if is_imm(o) else None)
        FACTS[v] = (rows, entry_at)
    # tail jumps to in-set VAs: fill from the sibling set
    out = []
    for b in body:
        out.append(b)
    head = ["// Generated by tools/dev/translate/xlate.py: PES function %s." % va,
            "// Constants baked from the user's image at generation time (VA-cited).",
            "// Committed under src/pes/translated; regenerate with tools/dev/translate/gen_translated.py.",
            '#include "pes_state.hpp"',
            '#include "pes_dispatch.hpp"',
            '#include "pes_cond.inl"',
            '#include "pes_stubs.hpp"',
            '#include <cstdlib>',
            ""]
    head.extend("void pes_fn_%s(PesState& s);" % sib[2:] for sib in sorted(em.siblings) if sib != va)
    # Structured control flow where the CFG allows it (flow.py). Loops and unmodelled forms keep their gotos.
    flat = [l for b in out for l in b.split("\n")]
    body = flow.structure_lines(["  " + l for l in flat])
    if body is None:
        body = ["  " + l for l in flat]
    # The constants are the function's own, so any number of these files can be compiled as one unit (CMake UNITY_BUILD).
    entry = ["  " + l for l in const_decls(em) + ro_decls(em)]
    if is_packed(v):  # asked for even where it is not used: the next piece must not find this one's
        entry.append("  const uint64_t _slot = pes_packed_enter(s);")
    elif any("_slot" in l for l in body):
        entry.append("  const uint64_t _slot = s.gpr[4];")
    if any("_slot" in l for l in entry):
        head.insert(head.index('#include "pes_dispatch.hpp"') + 1, '#include "pes_packed.hpp"')
    body = entry + body
    if locals_form:
        head.insert(head.index('#include "pes_dispatch.hpp"') + 1, '#include "pes_regs.hpp"')
        body = with_local_registers(body)
    src = head + ["", "void pes_fn_%s(PesState& s) {" % va[2:]] + body + ["}"]
    return src, []


def main():
    ap = __import__("argparse").ArgumentParser()
    ap.add_argument("--image", required=True)
    ap.add_argument("--asm", required=True)
    ap.add_argument("--va", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--pilot", nargs="*", default=[])
    a = ap.parse_args()
    va = "0x" + a.va.lower().replace("0x", "").upper()
    pilot = {"0x" + v.lower().replace("0x", "").upper() for v in a.pilot}
    text = open(a.asm, encoding="utf-8", errors="replace").read()
    src, _ = translate_one(a.image, text, va, pilot)
    if src is None:
        raise SystemExit("xlate: no instructions for %s" % va)
    # resolve tail jumps: JMP out-of-range to in-set VA -> sibling call
    with open(a.out, "w") as f:
        f.write("\n".join(src) + "\n")
    print("wrote %s (%d lines)" % (a.out, len(src)))


if __name__ == "__main__":
    main()
