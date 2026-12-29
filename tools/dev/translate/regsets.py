"""Which registers and flags a call between two translated functions has to move (the --locals form, pes_regs.hpp).

A function's facts are one row for each of its instructions: where it goes on, and what the C++ the translator wrote for it reads and
writes. The C++ is read, not the disassembly: it is what runs. Over the facts of the whole list, `summaries` works out for every
function the registers it may read before it writes them (on any path), those it writes on every path and those it writes on some;
`narrow` then gives every direct call the two sets it needs: what the caller has to store first (what the callee may read, and what it
writes on some paths only) and what the caller has to load again (all it may write). The Windows calling rule is not used.

Anything the facts do not show exactly takes the full sets: a call through a table, a model, a packed, wrapped or replaced function,
and any use of the state this file does not know.

A mask holds bits 0-15 for the general registers, 16-31 for the XMM registers, 32-36 for zf pf cf sf of.
"""
import re

ALL = (1 << 37) - 1
RSP = 1 << 4  # always stored and loaded: every call moves it
FLAGS = {name: 1 << (32 + i) for i, name in enumerate(("zf", "pf", "cf", "sf", "of"))}
ALL_FLAGS = sum(FLAGS.values())
# cond("..") reads these (pes_cond.inl)
CONDITION_FLAGS = {"e": ("zf",), "z": ("zf",), "ne": ("zf",), "nz": ("zf",), "c": ("cf",), "b": ("cf",), "nc": ("cf",), "ae": ("cf",),
                   "a": ("cf", "zf"), "be": ("cf", "zf"), "s": ("sf",), "ns": ("sf",), "o": ("of",), "no": ("of",), "p": ("pf",), "np": ("pf",),
                   "l": ("sf", "of"), "ge": ("sf", "of"), "g": ("zf", "sf", "of"), "le": ("zf", "sf", "of")}
MEMORY = {"rd", "wr", "rdf", "wrf", "rdd", "wrd", "rd128", "wr128", "wrv", "fill", "copy", "gs_base"}
MEMBER = re.compile(r"(?<![\w.])s\.(\w+)")
INDEX = re.compile(r"\[(\d+)\]")
ASSIGNS = re.compile(r"\s*=(?!=)")
ARGUMENT = re.compile(r"\((\d+)\s*[,)]")
CONDITION = re.compile(r"\(\"(\w+)\"\)")
CALLS = re.compile(r"(?<![\w.])(pes_fn_([0-9A-F]{9})|pes_\w+|_d\.fn)\(s(?=[,)])")
BARE = re.compile(r"(?<![\w.])s(?![\w.])")
BRANCHES = re.compile(r"\b(if|for|while|switch)\s*\(")
STRINGS = re.compile(r'(?<!cond\()"(?:[^"\\]|\\.)*"')


def effects(text):
    """(reads, writes on every run, writes, callee, runs on some paths only) of one instruction's C++. callee: None, the listed
    function it calls, or "full" for anything else that takes the state."""
    text = STRINGS.sub('""', text)
    callee = None
    for found in CALLS.finditer(text):
        target = int(found[2], 16) if found[2] else "full"
        callee = target if callee in (None, target) else "full"
    reads = may = must = halves = 0
    unknown = False
    for found in MEMBER.finditer(text):
        name, rest = found[1], text[found.end():]
        if name in ("gpr", "xmm"):
            index = INDEX.match(rest)
            if not index:
                unknown = True
                continue
            number, rest = int(index[1]), rest[index.end():]
            bit = 1 << (number + (16 if name == "xmm" else 0))
            half = INDEX.match(rest) if name == "xmm" else None
            if half:
                rest = rest[half.end():]
            if ASSIGNS.match(rest):
                may |= bit
                if half:
                    halves |= 1 << (2 * number + int(half[1]))
                else:
                    must |= bit
            else:
                reads |= bit
                if re.match(r"\s*[-+|&^]=", rest):
                    may |= bit
        elif name in ("v", "x_f32", "x_f64", "setv", "set_x_f32", "set_x_f64"):
            index = ARGUMENT.match(rest)
            if not index:
                unknown = True
                continue
            bit = 1 << (16 + int(index[1]))
            if name == "setv":
                may, must = may | bit, must | bit
            elif name.startswith("set_"):
                may, reads = may | bit, reads | bit
            else:
                reads |= bit
        elif name in FLAGS:
            if ASSIGNS.match(rest):
                may, must = may | FLAGS[name], must | FLAGS[name]
            else:
                reads |= FLAGS[name]
                if re.match(r"\s*[-+|&^]=", rest):
                    may |= FLAGS[name]
        elif name in ("cmp_ss", "cmp_sd"):
            may, must = may | ALL_FLAGS, must | ALL_FLAGS
        elif name == "cond":
            code = CONDITION.match(rest)
            if code and code[1] in CONDITION_FLAGS:
                reads |= sum(FLAGS[f] for f in CONDITION_FLAGS[code[1]])
            else:
                reads |= ALL_FLAGS
        elif name in ("push", "pop"):
            reads, may = reads | RSP, may | RSP
        elif name not in MEMORY:
            unknown = True
    # an XMM register written by halves is wholly written when both are
    for number in range(16):
        written = halves >> (2 * number) & 3
        if written == 3:
            must |= 1 << (16 + number)
        elif written:
            reads |= 1 << (16 + number)
    if BARE.search(CALLS.sub("", MEMBER.sub("", text))):
        unknown = True
    if unknown:
        callee = "full"
    conditional = bool(BRANCHES.search(text))
    if conditional:  # what a branch inside one instruction writes may not be written
        reads, must = reads | may, 0
    return reads, must, may, callee, conditional


def facts(lines, texts, jmpreg, label_of):
    """The rows of one function: lines its instructions (xlate's (address, mnemonic, operands)), texts the C++ of each, label_of(op)
    the address a branch operand names, else None."""
    at = {a: i for i, (a, _, _) in enumerate(lines)}
    rows = []
    for i, ((address, m, ops), text) in enumerate(zip(lines, texts)):
        info, targets, leaves = jmpreg.get(address), [], False
        named = label_of(ops[0]) if ops else None
        after = [lines[i + 1][0]] if i + 1 < len(lines) else [None]
        if m == "JMP":
            if info and info.get("words"):
                targets = [info["base"] + w for w in info["words"]] + [info["default"]]
            elif info and info.get("own"):
                targets = info["own"] + [None]
            elif named is not None and named in at:
                targets = [named]
            else:
                leaves = True
        elif m == "RET":
            leaves = True
        elif m not in ("INT3", "UD2"):
            targets = after
            if m != "CALL" and (m.startswith("J") or m == "LOOP") and named is not None:
                if named in at:
                    targets = after + [named]
                else:
                    leaves = True
        successors = [at[t] for t in targets if t in at]
        if any(t is not None and t not in at for t in targets):
            leaves = True
        reads, must, may, callee, conditional = effects(text)
        rows.append([successors, leaves, callee, conditional, reads, must, may])
    return rows


def _solve(rows, entry, summary):
    """(read before written, written on every path, written on some) of one function, its callees as `summary` has them."""
    n = len(rows)
    live, every, may = [0] * n, [ALL] * n, 0
    calls = [summary(row[2]) if row[2] is not None else (0, 0, 0) for row in rows]
    for row, call in zip(rows, calls):
        may |= row[6] | call[2]
    changed = True
    while changed:
        changed = False
        for i in range(n - 1, -1, -1):
            successors, leaves, callee, conditional, reads, must, _ = rows[i]
            read_by_call, written_by_call, _ = calls[i]
            after_live, after_every = 0, ALL
            for j in successors:
                after_live |= live[j]
                after_every &= every[j]
            if conditional:  # a taken branch leaves through the call, the other path goes on without it
                if leaves:
                    after_every &= written_by_call if callee is not None else 0
                written_by_call = 0
            elif leaves:
                after_every = 0 if not successors and callee is None else after_every if successors else 0
            new_live = reads | (read_by_call & ~must) | (after_live & ~(must | written_by_call))
            new_every = must | written_by_call | after_every
            if new_live != live[i] or new_every != every[i]:
                live[i], every[i], changed = new_live, new_every, True
    return live[entry], every[entry] if n else 0, may


def summaries(functions):
    """{address: (read before written, written on every path, written on some)} for {address: (rows, entry)}, to a fixed point
    over the calls. A callee the dictionary lacks, or one whose rows are None, takes everything."""
    full = (ALL, 0, ALL)
    out = {va: (full if body[0] is None else (0, ALL, 0)) for va, body in functions.items()}
    callers = {}
    for va, (rows, _) in functions.items():
        for row in rows or ():
            if isinstance(row[2], int):
                callers.setdefault(row[2], set()).add(va)

    def summary(callee):
        return out.get(callee, full)

    todo = [va for va, body in functions.items() if body[0] is not None]
    queued = set(todo)
    while todo:
        va = todo.pop()
        queued.discard(va)
        new = _solve(*functions[va], summary)
        if new != out[va]:
            out[va] = new
            for caller in callers.get(va, ()):
                if caller not in queued:
                    queued.add(caller)
                    todo.append(caller)
    return out


def call_sets(summary):
    """(the registers a caller stores before the call, those it loads again after it) for a callee's summary."""
    read, every, some = summary
    return read | (some & ~every) | RSP, some | RSP


LENT = re.compile(r"\bpes_fn_([0-9A-F]{9})\(s\.lend\(\)")


def narrow(text, found):
    """text with the sets of `found` at every direct call whose callee does not need them all."""
    def one(call):
        va = int(call[1], 16)
        if va not in found:
            return call[0]
        store, load = call_sets(found[va])
        if store == ALL and load == ALL:
            return call[0]
        return "pes_fn_%s(s.lend<0x%XULL, 0x%XULL>()" % (call[1], store, load)
    return LENT.sub(one, text)
