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


def _components(functions):
    """The strongly connected components of the call graph (Tarjan, without recursion), callees before their callers."""
    calls = {va: [row[2] for row in rows or () if row[2] in functions] for va, (rows, _) in functions.items()}
    order, low, stack, on = {}, {}, [], set()
    for root in functions:
        if root in order:
            continue
        work = [(root, iter(calls[root]))]
        order[root] = low[root] = len(order)
        stack.append(root)
        on.add(root)
        while work:
            va, rest = work[-1]
            for callee in rest:
                if callee not in order:
                    order[callee] = low[callee] = len(order)
                    stack.append(callee)
                    on.add(callee)
                    work.append((callee, iter(calls[callee])))
                    break
                if callee in on:
                    low[va] = min(low[va], order[callee])
            else:
                work.pop()
                if work:
                    low[work[-1][0]] = min(low[work[-1][0]], low[va])
                if low[va] == order[va]:
                    component = []
                    while not component or component[-1] != va:
                        component.append(stack.pop())
                        on.discard(component[-1])
                    yield component


def _settle(values, step, dependents):
    """values[i] = step(i) until nothing changes; dependents[i] are the rows to look at again when values[i] does."""
    todo = list(range(len(values)))  # popped from the end: a function's rows mostly go on to later ones
    queued = bytearray([1]) * len(values)
    while todo:
        i = todo.pop()
        queued[i] = 0
        new = step(i)
        if new != values[i]:
            values[i] = new
            for j in dependents[i]:
                if not queued[j]:
                    queued[j] = 1
                    todo.append(j)


def summaries(functions):
    """{address: (read before written, written on every path, written on some)} for {address: (rows, entry)}, to a fixed point
    over the calls. A callee the dictionary lacks, or one whose rows are None, takes everything.

    One cycle of the call graph at a time, callees first, and one instruction at a time inside it: a cycle of this game's holds
    hundreds of functions, and solving whole functions again for every change in it takes many minutes."""
    full = (ALL, 0, ALL)
    out = {va: full for va, (rows, _) in functions.items() if rows is None}
    for component in _components(functions):
        if component[0] in out:
            continue
        rows, entries = [], {}  # all the component's rows, successors as indices into this one list
        for va in component:
            own, entry = functions[va]
            base = len(rows)
            entries[va] = base + entry
            rows.extend(([base + j for j in row[0]], *row[1:]) for row in own)
        dependents = [[] for _ in rows]
        some = 0  # what any member may write, any member may write: they all reach each other
        for i, row in enumerate(rows):
            for j in row[0]:
                dependents[j].append(i)
            callee = row[2]
            some |= row[6]
            if callee in entries:
                dependents[entries[callee]].append(i)
            elif callee is not None:
                some |= out.get(callee, full)[2]

        every = [ALL] * len(rows)

        def written(callee):
            entry = entries.get(callee)
            return every[entry] if entry is not None else out.get(callee, full)[1]

        def on_every_path(i):
            successors, leaves, callee, conditional, _, must, _ = rows[i]
            after = ALL
            for j in successors:
                after &= every[j]
            call = written(callee) if callee is not None else 0
            if conditional:  # a taken branch leaves through the call, the other path goes on without it
                return must | (after & call if leaves else after)
            if leaves and not successors:
                after = 0
            return must | call | after

        _settle(every, on_every_path, dependents)
        live = [0] * len(rows)

        def read_first(i):
            successors, _, callee, conditional, reads, must, _ = rows[i]
            after = 0
            for j in successors:
                after |= live[j]
            if callee is None:
                return reads | (after & ~must)
            entry = entries.get(callee)
            read = live[entry] if entry is not None else out.get(callee, full)[0]
            return reads | (read & ~must) | (after & ~(must if conditional else must | written(callee)))

        _settle(live, read_first, dependents)
        for va in component:
            out[va] = (live[entries[va]], every[entries[va]], some)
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
