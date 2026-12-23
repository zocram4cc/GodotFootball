#!/usr/bin/env python3
"""pdata.py: function starts, extents and decode from the image's .pdata (the exception directory's RUNTIME_FUNCTION table).

The one place the tools learn what a function is without the Ghidra bridge. A .pdata entry is NOT always a function:
- A chained entry (UNWIND_INFO flag 4: a PGO hot/cold or unwind-state split; 40,135 of 158,648 entries on the PES
  image) is a chunk of the function its unwind info names, directly or through other chunks.
- An unchained entry that starts where the code of the entry before it falls through (that code's control flow reaches
  its end without a ret or jump: 0x140005530's range ends in `jl`, and 0x140005549 holds the rest of the body) is the
  continuation of that function.
- So is an unchained entry after a call that ends the range before it, when its unwind codes are in effect at its first byte
  (0x140024FAB, `add rsp, 0x158; ret` under 0x140023B40): a frame that stands before the first instruction is another entry's.
  819 entries of the PES image are such, none of them a function the ledger knows.
- A function's extent is its head entry, its chunks and its continuations (and theirs), adjacent ranges joined.
- A function with no entry (a leaf or a thunk: x64 needs no unwind data for a frameless function) is a function start
  that runs to the next entry start at most.
- A decode never leaves the extent, and a closure walk never admits an address inside an extent other than the head's
  start (a chunk or continuation start, a label, the middle of an instruction) as a function.
- decode(): the instructions of a function. Each range of the extent decodes from its first byte and stops at its first
  ret or tail jump with no forward branch of that range still pending (a range can end in an inline jump table); code
  that only a jump from another range reaches (a cold chunk jumping back into the hot part) is decoded from the target.
"""
import re
import bisect
import json
import os
import struct

IMAGE_BASE = 0x140000000
MAX_RANGE = 0x10000  # how far apart a function and its chunks or switch cases lie at most; an entry over MAX_FN is corrupt
HEADER_BYTES = 0x1000  # the image's headers, below its first section: no table lies there
MAX_UNCHECKED_CASES = 256
MAX_FN = 0x100000
UNW_FLAG_CHAININFO = 0x20  # flag 4 in the high five bits of the UNWIND_INFO's first byte
UNW_SLOTS = {0: 1, 1: 2, 2: 1, 3: 1, 4: 2, 5: 3, 8: 2, 9: 3, 10: 1}  # unwind operation -> its 2-byte slots (a large alloc with info 1: 3)
UNW_PUSH, UNW_ALLOC_LARGE, UNW_ALLOC_SMALL = 0, 1, 2
# A range whose last instruction is one of these does not fall into the entry after it. A call may be a noreturn call
# (the next entry is then another function), so it is no fall-through either, unless the next entry starts with a frame.
NO_FALL = ("ret", "jmp", "call", "ud2", "int3", "hlt", "nop")
NO_NEXT = ("ret", "jmp", "ud2", "int3", "hlt")  # no instruction runs after one of these
# General registers by family, so `ecx` and `rcx` name one register (the switch resolver, _switch_targets).
_PARENT = {}
for _n in ("ax", "bx", "cx", "dx", "si", "di", "bp", "sp"):
    for _p in (_n, "e" + _n, "r" + _n):
        _PARENT[_p] = "r" + _n
for _i in range(8, 16):
    for _s in ("", "d", "w", "b"):
        _PARENT["r%d%s" % (_i, _s)] = "r%d" % _i
_RIP_MEM = re.compile(r"\[rip ([+-]) (0x[0-9a-f]+)\]")
_IDX_MEM = re.compile(r"\[(\w+) \+ (\w+)(\*\d)?(?: ([+-]) (0x[0-9a-f]+))?\]")
KNOWN = None  # function starts known from the ledger (known_starts); a test sets frozenset() to use none
LEDGER = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "ledger", "universe.json")


def known_starts():
    """The VAs the ledger universe knows as functions (Ghidra's list, the specs, every recorded function). An entry
    among them heads a function even when the entry before it falls into it: 113 of them are such (0x1400167D0)."""
    global KNOWN
    if KNOWN is None:
        with open(LEDGER, encoding="utf8") as f:
            KNOWN = frozenset(int(k, 16) for k in json.load(f)["functions"])
    return KNOWN


def falls(instructions):
    """{address: the next instruction's address} for the instructions of a decode (sorted) whose next instruction the decode does not
    hold next: a branch that ends a chunk (0x1400BCB64 `je`, and 0x1400BCB66 heads another entry), or code that jumps into the middle
    of itself (the packer's)."""
    return {i.address: i.address + i.size for i, n in zip(instructions, instructions[1:])
            if n.address != i.address + i.size and i.mnemonic not in NO_NEXT and not (i.mnemonic == "int" and i.op_str == "0x29")}

def table_run(word_bytes, is_case):
    """The length of a switch's dword table that no bounds check gives (an index masked with `and`, or checked by another branch): its
    entries as long as they name a case. An entry too many is harmless: the emitted switch compares the entry, not the index."""
    n = 0
    while n < MAX_UNCHECKED_CASES:
        raw = word_bytes(n)
        if len(raw) < 4 or not is_case(struct.unpack("<I", raw)[0]):
            break
        n += 1
    return n


class Pdata:
    def __init__(self, img):
        """img: a binary file object over the flat image (file offset = VA - IMAGE_BASE)."""
        self.img = img
        img.seek(0x3C)
        lfa = struct.unpack("<I", img.read(4))[0]
        img.seek(lfa)
        if img.read(4) != b"PE\0\0":
            raise SystemExit("pdata: not a PE image")
        _, nsec, _, _, _, optsz, _ = struct.unpack("<HHIIIHH", img.read(20))
        opt = img.read(optsz)
        exc_rva, exc_size = struct.unpack_from("<II", opt, 112 + 8 * 3)
        self.unwind = {}  # entry -> its UNWIND_INFO
        entries, parent, self.dropped = {}, {}, 0  # dropped: corrupt entries (empty, or longer than MAX_FN)
        for i in range(0, exc_size - 11, 12):
            begin, end, unwind = struct.unpack("<III", self.read(IMAGE_BASE + exc_rva + i, 12))
            if not 0 < end - begin <= MAX_FN:
                self.dropped += 1
                continue
            if IMAGE_BASE + begin in entries:
                continue
            entries[IMAGE_BASE + begin] = IMAGE_BASE + end
            self.unwind[IMAGE_BASE + begin] = IMAGE_BASE + unwind
            if unwind & 1:
                continue  # an indirect unwind reference: none on the PES image
            info = self.read(IMAGE_BASE + unwind, 4)
            if info[0] & UNW_FLAG_CHAININFO:  # the parent's RUNTIME_FUNCTION follows the (even-padded) unwind codes
                at = IMAGE_BASE + unwind + 4 + ((info[2] + 1) & ~1) * 2
                parent[IMAGE_BASE + begin] = IMAGE_BASE + struct.unpack("<I", self.read(at, 4))[0]
        self.entries = entries  # every entry: begin -> end
        self.starts = sorted(entries)
        self.root = {b: self._root_of(b, parent) for b in parent}  # chunk begin -> the unchained entry it chains to
        self.ends = {b: e for b, e in entries.items() if b not in self.root}  # unchained entries: begin -> end
        self.chunks = {}  # unchained entry -> its chunk entries
        for c, r in self.root.items():
            self.chunks.setdefault(r, []).append(c)
        self.by_end = {}  # end -> the entries ending there
        for b, e in entries.items():
            self.by_end.setdefault(e, []).append(b)
        self._md = None
        self.forget_joins()

    def forget_joins(self):
        """Drops what was worked out from the known starts (after KNOWN changed)."""
        self._fall, self._head_of, self._extent = {}, {}, {}

    @staticmethod
    def _root_of(begin, parent):
        for _ in range(len(parent) + 1):
            if begin not in parent:
                return begin
            begin = parent[begin]
        raise SystemExit("pdata: a chain of chained unwind entries loops")

    @staticmethod
    def _join(ranges):
        """Sorted ranges with the adjacent ones merged (a chunk that continues the code before it falls through)."""
        out = []
        for b, e in sorted(ranges):
            if out and b <= out[-1][1]:
                out[-1] = (out[-1][0], max(out[-1][1], e))
            else:
                out.append((b, e))
        return out

    def read(self, va, n):
        self.img.seek(va - IMAGE_BASE)
        return self.img.read(n)

    def _falls_into(self, b):
        """The unchained entry that the code of entry b falls into at its end (adjacent, entered by fall-through),
        else None."""
        if b not in self._fall:
            nxt = self.entries[b]
            self._fall[b] = nxt if nxt in self.ends and nxt not in known_starts() and self._falls_off(b, self._starts_with_frame(nxt)) else None
        return self._fall[b]

    def _falls_off(self, b, after_call=False):
        """True if the walk of entry b reaches its end without a ret or jump (a last instruction that is no
        terminator); after_call: a call, with its padding `nop`, falls through too."""
        out = {}
        if self._walk(self._md_get(), b, self.entries[b], out, set(), set(), []):
            return True
        if not after_call or not out:
            return False
        at = sorted(out)
        if at[-1] + out[at[-1]].size != self.entries[b]:
            return False
        last = next((out[a].mnemonic for a in reversed(at) if out[a].mnemonic != "nop"), None)
        return last == "call"

    def _starts_with_frame(self, b):
        """True if a push or a stack allocation of entry b's unwind codes is in effect at its first byte."""
        info = self.unwind[b]
        if info & 1:
            return False
        count = self.read(info, 4)[2]
        codes, i = self.read(info + 4, 2 * count), 0
        while i < count:
            offset, op, arg = codes[2 * i], codes[2 * i + 1] & 15, codes[2 * i + 1] >> 4
            if offset == 0 and op in (UNW_PUSH, UNW_ALLOC_LARGE, UNW_ALLOC_SMALL):
                return True
            i += 3 if op == UNW_ALLOC_LARGE and arg else UNW_SLOTS.get(op, 1)
        return False

    def _head(self, b):
        """The entry that heads the function holding entry b: its chunk's root, and the entry whose code falls into
        it, repeatedly."""
        if b not in self._head_of:
            h = self.root.get(b, b)
            before = [p for p in self.by_end.get(h, ()) if self._falls_into(p) == h]
            self._head_of[b] = self._head(before[0]) if before else h
        return self._head_of[b]

    def end_of(self, va):
        """The end of the .pdata range that starts at va (None if va is not an unchained entry)."""
        return self.ends.get(va)

    def _static(self, b):
        """The ranges of unchained entry b by the unwind data alone: its range, its chunks and its continuations (and
        theirs), adjacent ranges joined."""
        todo, seen = [b], []
        while todo:
            e = todo.pop()
            seen.append(e)
            todo.extend(self.chunks.get(e, ()))
            nxt = self._falls_into(e)
            if nxt is not None:
                todo.append(nxt)
        return self._join([(e, self.entries[e]) for e in seen])

    def extent(self, va):
        """The sorted (begin, end) ranges of the function with a .pdata entry that starts at va (None if va does not
        head such a function): its range, its chunks and continuations, and the unchained entries its conditional
        jumps land in (an unwind region without a chain: 0x14008C980 `je 0x14008C9EA`), adjacent ranges joined. A `jmp`
        to another entry is a tail call, never part of the body (0x14084DF20 `jmp 0x140857010`).
        ponytail: a conditional tail call to another function is absorbed too (it executes inline, same result), and
        an entry more than MAX_RANGE away is never absorbed."""
        if va not in self.ends or self._head(va) != va:
            return None
        if va not in self._extent:
            ranges = self._static(va)
            while True:
                cond = set()
                self._walk_ranges(self._md_get(), ranges, {}, set(), cond, [])
                new = {self._entry(t) for t in cond if not any(b <= t < e for b, e in ranges)}
                new = [e for e in sorted(x for x in new if x is not None)
                       if e not in self.root and abs(e - va) < MAX_RANGE]
                if not new:
                    break
                ranges = self._join(ranges + [r for e in new for r in self._static(e)])
            self._extent[va] = ranges
        return self._extent[va]

    def next_start(self, va):
        """The first .pdata entry start (chunks included) strictly above va (None past the last)."""
        i = bisect.bisect_right(self.starts, va)
        return self.starts[i] if i < len(self.starts) else None

    def _entry(self, va):
        i = bisect.bisect_right(self.starts, va) - 1
        return self.starts[i] if i >= 0 and va < self.entries[self.starts[i]] else None

    def containing(self, va):
        """The start of the function whose extent holds va (None if none does)."""
        b = self._entry(va)
        return None if b is None else self._head(b)

    def is_boundary(self, va):
        """True if va can start a function: the head of a .pdata function, or an address outside every .pdata entry (a
        leaf or a thunk has no entry; 0x140849D70 follows a jump table, not int3 padding). An address inside an extent
        other than its head's start, a chunk or continuation start included, is a label or mid-instruction: never a
        callee."""
        if va in self.ends:
            return self._head(va) == va
        return va > IMAGE_BASE and self._entry(va) is None

    def same_body(self, a, b):
        """True if a and b can lie in one function: the same extent, or both outside every entry with no entry start
        between them (one pdata-less leaf region).
        ponytail: two pdata-less leaves with no entry between them count as one body; the pdata-less region has no
        function ends to tell them apart (a ledger of Ghidra function starts would)."""
        ca, cb = self.containing(a), self.containing(b)
        if ca is not None or cb is not None:
            return ca == cb
        lo, hi = sorted((a, b))
        nxt = self.next_start(lo)
        return nxt is None or nxt > hi

    def indirect_kind(self, va):
        """'call', 'jmp reg' or 'jmp mem' if the instruction at va is an indirect branch (FF /2, FF /4; legacy and REX
        prefixes skipped), else None. A `jmp reg` inside a function is a switch dispatch (cases are labels of that
        function) or a register tail call."""
        blob = self.read(va, 8)
        i = 0
        while i < len(blob) and (blob[i] in (0x66, 0x67, 0xF0, 0xF2, 0xF3, 0x2E, 0x3E, 0x26, 0x64, 0x65, 0x36)
                                 or 0x40 <= blob[i] <= 0x4F):
            i += 1
        if i + 1 >= len(blob) or blob[i] != 0xFF:
            return None
        reg, mod = (blob[i + 1] >> 3) & 7, blob[i + 1] >> 6
        return "call" if reg == 2 else ("jmp reg" if mod == 3 else "jmp mem") if reg == 4 else None

    def ranges_of(self, va):
        """The ranges a function at va may span: its extent if it has a .pdata entry; a leaf or thunk (no entry, still
        a boundary) runs to the next entry start at most. None if va is not a function boundary."""
        if va in self.ends:
            return self.extent(va)
        if not self.is_boundary(va):
            return None
        nxt = self.next_start(va)
        return [(va, va + MAX_FN if nxt is None else min(va + MAX_FN, nxt))]  # not MAX_RANGE: 0x1401E7130 is a leaf of over 64 KB

    def decode(self, md, va, label=None):
        """The capstone instructions of the function at va, sorted by address; None if va is not a function boundary.
        md: a capstone Cs (x86-64); its detail setting is the caller's. label: an address of the extent that control enters from
        outside (another chunk's jump table, 0x1400BCB5D); it is walked too, unless it cuts an instruction the walk decoded."""
        ranges = self.ranges_of(va)
        if ranges is None:
            return None
        out, data = {}, []  # data: the switch tables' spans inside the extent (bytes the walk never decodes as code)
        self._walk_ranges(md, ranges, out, set(), set(), data)
        if label is not None and any(b <= label < e for b, e in ranges) and not any(a <= label < a + i.size for a, i in out.items()):
            self._walk_ranges(md, ranges, out, set(), set(), data, [label])
        # A range that starts inside a switch table is that table, not code (1409182F4, a chunk chained to 1440D2670).
        tables = [(b, e) for b, e in ranges if any(lo <= b < hi for lo, hi in data)]
        return [out[a] for a in sorted(out) if not any(b <= a < e for b, e in tables)]

    def _switch_targets(self, out, jmp, data):
        """The case targets of the switch dispatch that ends in `jmp reg`, read from its table; [] when the pattern is not
        there. The pattern is xlate.prepass's: cmp idx,N; ja default; lea base,[image]; [movzx map,[base+idx+d];]
        mov r,[base+idx*4+disp]; add r,base; jmp r. out: the instructions decoded so far (address -> instruction); data: the list the table spans are appended to."""
        reg = _PARENT[jmp.op_str.strip()]
        prev = [out[a] for a in sorted((a for a in out if a < jmp.address), reverse=True)[:24]]

        def split(i):
            dst, _, src = i.op_str.partition(", ")
            return _PARENT.get(dst), src

        base = next((_PARENT.get(src) for i in prev[:12] if i.mnemonic == "add" for d, src in [split(i)] if d == reg), None)
        load = next((_IDX_MEM.search(src) for i in prev[:12] if i.mnemonic == "mov" for d, src in [split(i)]
                     if d == reg and "*4" in src), None)
        base_va = None
        for i in prev:
            d, src = split(i)
            if base is None or d != base or i.mnemonic in ("cmp", "test"):
                continue
            rip = _RIP_MEM.search(src) if i.mnemonic == "lea" else None
            if rip:
                base_va = i.address + i.size + (-1 if rip.group(1) == "-" else 1) * int(rip.group(2), 16)
            break
        count = None
        for k, i in enumerate(prev[:20]):
            if i.mnemonic == "ja":
                prior = prev[k + 1] if k + 1 < len(prev) else None
                if prior is not None and prior.mnemonic == "cmp":
                    try:
                        count = int(prior.op_str.rpartition(", ")[2], 16) + 1
                    except ValueError:
                        pass
                break
        if load is None or base is None:
            return []
        disp = int(load.group(5), 16) * (-1 if load.group(4) == "-" else 1) if load.group(5) else 0
        # The nearest write above can belong to another path, or the `lea` sit past the window (0x142399F40). The compiler's tables are
        # all relative to the image base, so that is the base then, when every entry it gives lies near the jump.
        guessed = base_va is None
        if guessed:
            base_va = IMAGE_BASE
            if disp < HEADER_BYTES:
                return []
        n = count
        map_va = None
        for i in prev[:16] if count is not None else ():  # a byte map feeds the dword table index: the table holds max(map) + 1 words
            m = _IDX_MEM.search(i.op_str) if i.mnemonic in ("movzx", "movsx", "movsxd") else None
            if m and not m.group(3) and base in (_PARENT.get(m.group(1)), _PARENT.get(m.group(2))) and m.group(5):
                map_va = base_va + int(m.group(5), 16) * (-1 if m.group(4) == "-" else 1)
                n = max(self.read(map_va, count)) + 1
                break
        if n is None:
            n = table_run(lambda k: self.read(base_va + disp + 4 * k, 4), lambda w: abs(base_va + w - jmp.address) < MAX_RANGE)
        raw = self.read(base_va + disp, 4 * n)
        if n == 0 or len(raw) < 4 * n:
            return []
        targets = [base_va + w for w in struct.unpack("<%dI" % n, raw)]
        if guessed and not all(abs(t - jmp.address) < MAX_RANGE for t in targets):
            return []
        if map_va is not None:
            data.append((map_va, map_va + count))  # the byte map: count bytes, data
        data.append((base_va + disp, base_va + disp + 4 * n))  # the dword table: n words, data
        return targets

    def _md_get(self):
        if self._md is None:
            import capstone
            self._md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
        return self._md

    def _walk_ranges(self, md, ranges, out, targets, cond, data, starts=None):
        """Walk every range of a function from its first byte, then from each jump target in a range that no walk has
        decoded (code only another range reaches). out: address -> instruction; targets: every direct jump target;
        cond: the targets of conditional jumps. starts: where to walk from instead of the ranges' first bytes."""
        tried = set()
        todo = starts or [b for b, _ in ranges]
        while todo:
            b = todo.pop(0)
            if b in out or b in tried:
                continue
            tried.add(b)
            r = next(r for r in ranges if r[0] <= b < r[1])
            self._walk(md, b, min(r[1], b + MAX_FN), out, targets, cond, data)
            todo.extend(t for t in sorted(targets) if t not in out and any(x <= t < y for x, y in ranges))

    def _walk(self, md, begin, end, out, targets, cond, data):
        """Decode [begin, end) into out, stopping at the first ret or tail jump out of the range with no forward
        branch into the range still pending, or at an address already decoded. Adds every direct jump target to
        targets. True if the walk reached the end of the range with a last instruction that falls through."""
        pending, last = set(), None
        for ins in md.disasm(self.read(begin, end - begin), begin):
            if any(ins.address < hi and ins.address + ins.size > lo for lo, hi in data):
                return False  # a switch table's bytes are data, never code: the walk ends; its targets decode from their own starts
            if ins.address in out:
                return False
            out[ins.address] = last = ins
            m = ins.mnemonic
            tgt = None
            if m.startswith("j"):
                try:
                    tgt = int(ins.op_str, 16)
                except ValueError:
                    # jmp reg: a switch (case blocks can lie past the first ret: 0x1408653E0), its table gives the targets
                    for t in self._switch_targets(out, ins, data) if m == "jmp" and ins.op_str.strip() in _PARENT else ():
                        targets.add(t)
                        if begin <= t < end:
                            pending.add(t)
            if tgt is not None:
                targets.add(tgt)
                if m != "jmp":
                    cond.add(tgt)
                if begin <= tgt < end:
                    pending.add(tgt)
            if m == "ret" or (m == "jmp" and tgt is not None and not begin <= tgt < end):
                pending = {t for t in pending if t > ins.address}
                if not pending:
                    return False
        return last is not None and last.address + last.size == end and last.mnemonic not in NO_FALL
