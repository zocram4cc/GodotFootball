#!/usr/bin/env python3
"""gen_translated.py: the committed translated layer (src/pes/translated).

Each bit-exact record is translated under the universe and stub map its own
diff run used (driver.universe_of + the function's runnable extras), and so is
every direct callee that diff build compiled, transitively (driver.build_and_diff).
Each committed body is therefore the translation its record's proof used.
A callee that is not itself recorded bit-exact is committed under closure/,
with a banner naming its harness record: the recorded callers link it, and
its behaviour is proven only through their diffs.

Output:
  <root>/<subsystem>/pes_fn_<VA>.cpp   recorded functions, one per file
  <root>/closure/pes_fn_<VA>.cpp       callee closure members
  <root>/translated.hpp                declarations of every committed function (for GF-side callers only)
  <root>/pes_dispatch_gen.cpp          indirect-call table over the same set (the one TU naming every function)

Usage:
  gen_translated.py --image IMG [--root DIR]     regenerate the layer
  gen_translated.py --image IMG --check          exit 1 on any drift
  gen_translated.py --image IMG --whole DIR      every in-scope function of the ledger's universe, and all they call, in one pass
                                                 (not committed: DIR is build-tree scratch), with a report of what is left open

A committed function whose first three lines contain "hand-refined" is not
compared: its bit-exact proof is the harness check, not this regeneration.
"""
import argparse
import functools
import glob
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import driver  # noqa: E402  (the universe, stub map and translator the diff runs use)
import gen_dispatch  # noqa: E402
import pdata  # noqa: E402
import xlate  # noqa: E402

# stubs.json native_services: GF-native implementations the dispatch table sends these VAs to. Never translated, and never walked
# through: a closure member that is native is replaced by its native service (natives stay natives).
NATIVE_VAS = frozenset(gen_dispatch.natives())

ROOT = os.path.join(driver.REPO, "src", "pes", "translated")
# (committed results file, spec subdirectory of tools/dev/diffharness/specs).
SETS = (("results.json", "pilot"), ("results_impure.json", "impure"),
        ("results_cutscene.json", "cutscene"), ("results_presentation.json", "presentation"),
        ("results_core.json", "core"), ("results_stoppage.json", "stoppage"),
        ("results_fixdemo.json", "fixdemo"), ("results_trapaction.json", "trapaction"),
        ("results_dribble.json", "dribble"), ("results_proccam.json", "proccam"),
        ("results_kickkind.json", "kickkind"), ("results_kickshot.json", "kickkind"), ("results_kick.json", "kick"),
        ("results_kickbranch.json", "kick"), ("results_kickleaf.json", "kick"), ("results_kickgate.json", "kick"),
        ("results_kickballnear.json", "kick"), ("results_kickjoints.json", "kick"), ("results_animelayer.json", "kick"),
        ("results_throwin.json", "kick"),
        ("results_kickroot.json", "kickroot"), ("results_kickturn.json", "kickroot"),
        ("results_aiconcepts.json", "aiconcepts"), ("results_motion.json", "motion"), ("results_teampass.json", "teampass"),
        ("results_gkdribble.json", "gkdribble"),
        ("results_press.json", "press"), ("results_framebuild.json", "framebuild"))
CALLEE = re.compile(r"pes_fn_([0-9A-Fa-f]+)\(")
HAND_REFINED = "hand-refined"
CLOSURE = "closure"
# Calls the translator links through the dispatch table (a virtual tail jump, `jmp [rax+0x18]`), which the closure walk
# over direct `pes_fn_` calls cannot see: caller -> the one target the table resolves to in PES. 0x141F61CC0 ends in the
# FixDemo list's virtual expand (vtable 0x142BA67D0 slot 3 = 0x141F616F0); a layer without it aborts there at run time.
INDIRECT_EDGES = {
    # 0x1405E4460 calls one of the functions of three tables in .data (0x143449DB0, 0x143449E10, 0x143449E40, read at 0x1405E4597,
    # 0x1405E458D and 0x1405E45A5). Its recorded cases reach 0x1405D60B0, the team AI job of 23-12-26 (seq1587) 0x1405D3E70.
    "0x1405E4460": ("0x1405D3E70", "0x1405D7DF0", "0x1405D6840", "0x1405D4380", "0x1405D4750", "0x1405D7170", "0x1405D60B0", "0x1405D8300",
                    "0x1405D5030", "0x1405D56B0", "0x1405D5BC0", "0x1405D71B0"),
    "0x141F61CC0": ("0x141F616F0",),
    # 0x141F616F0's `__ehvec_dtor` callbacks (0x140400F50, 0x140400DF0, 0x140B28910) are called through a function pointer.
    "0x141F616F0": ("0x140400F50", "0x140400DF0", "0x140B28910"),
    # 0x1415A01DC is the CFG check thunk `jmp [IAT]`; the unpacked image's slot holds a bare `ret` (0x1415A02B0).
    "0x1415A01DC": ("0x1415A02B0",),
    # 0x1406F6CE0 (kick joints) dispatches its action slot through a vtable read ([obj] then slot +0x90, pes_dispatch_lookup). Every
    # distinct code target of that slot across the anime::match::action vtables (94 MSVC-RTTI vtables; pes-port-StallBreaker7.md) is
    # listed: 35 VAs. 0x141794410 is DemoAction's slot, shared by 42 vtables.
    "0x1406F6CE0": (
        "0x140727D90", "0x14072C550", "0x1407318F0", "0x140731A70", "0x1407348F0", "0x14073DD50", "0x140743610", "0x1407436E0",
        "0x14074A590", "0x140770290", "0x140774680", "0x140775A90", "0x140781440", "0x140783840", "0x140785AF0", "0x140789D00",
        "0x140789F60", "0x140791DD0", "0x14079DBB0", "0x1407A1490", "0x1407A2660", "0x1407A3190", "0x1407C4FA0", "0x1407D1DC0",
        "0x1407E11B0", "0x1407E6DC0", "0x1407EBF80", "0x1407EE930", "0x1407EF440", "0x1407EFEE0", "0x1407F0920", "0x140806E00",
        "0x1408549C0", "0x140854A70", "0x141794410",
    ),
    # 0x14159EFF8 is the array constructor loop (`call rsi` at 0x14159F039 with rsi = the element constructor the caller passes in
    # r9). The element constructors are the r9 constants of its layer callers (every caller in the layer, scanned): the ones PES's
    # seq203 replay reached (trace.json site 0x14159F039: 0x140400DF0, 0x141F55A10, 0x14086CDE0) and the rest, which the find-or-create
    # creators and object constructors of the else arm pass (0x140A3B9B0 and 0x140A3BA90 are the constructors of the creator 0x141F53B80's
    # object; the others are the same kind of caller). A caller's element constructor is a function pointer the closure walk cannot see.
    "0x14159EFF8": ("0x140400DF0", "0x141F55A10", "0x14086CDE0", "0x140A3BA90", "0x140A3B9B0", "0x140A81910", "0x140A81860",
                    "0x141E9B100", "0x1414D0670", "0x141F4CC10", "0x140A67800", "0x142117430", "0x142119250", "0x14212DC40",
                    "0x142137F20"),
    # 0x1419F76E0 (the FixDemo object's constructor-notify) calls its engine singleton's vtable slot +0x60 (site 0x1419F787E in PES's
    # replay of seq203, trace.json): 0x141B3D6F0, a thunk into the slot allocator 0x141B3DFB0.
    "0x1419F76E0": ("0x141B3D6F0",),
    # 0x141B55730 (the registry's find-or-create) calls the callbacks its caller passes: the not-found callback 0x140421F40, the
    # creator 0x14216A8A0 (a DemoInfo name's first use: GF's registry holds only the camera names, so MATCH/DEMO_INFO and MATCH/ENV
    # are created here), the assign 0x141F53C60, the release 0x14048B6A0 and the GameImpl wrapper 0x14217D310 (PES's seq203 replay
    # dispatches the last two, trace.json sites 0x141B557BB and 0x141B5575B).
    # The camera target info's creator 0x14086C830 (0x140871FF0 -> 0x141B55730 on a CAMERA name GF's registry does not hold).
    "0x141B55730": ("0x140421F40", "0x14216A8A0", "0x141F53B80", "0x141F53AB0", "0x14086C830", "0x141F53C60", "0x14048B6A0", "0x14217D310"),
    # 141F5A8B0's indirect calls (sites 0x141F5A8C0, 0x141F5A8DA, 0x141F5A8E3, 0x141F5A8EC in PES's replay of seq203, trace.json):
    # the scene-object dispatcher 0x141F608F0 (a type switch on 0x70001..0x70026) and three more.
    "0x141F5A8B0": ("0x141F608F0", "0x141F616F0", "0x141F5F330", "0x141F60890"),
}


def spec_dir(name):
    return os.path.join(driver.REPO, "tools", "dev", "diffharness", "specs", name)


@functools.lru_cache(maxsize=None)
def rows():
    """((set name, record), ...) for every record, in set order. Each results file is parsed once per process: the
    layer has thousands of roots, and every one of them asks for its row, the recorded set and the bounded set."""
    out = []
    for fname, name in SETS:
        with open(os.path.join(HERE, fname)) as f:
            out += [(name, r) for r in json.load(f)["results"]]
    return tuple(out)


def records():
    """[(VA, set name, diffed, failure class)] for every record, in set order."""
    return [(r["va"], name, bool(r.get("diffed")), r.get("failure_class")) for name, r in rows()]


@functools.lru_cache(maxsize=None)
def closure_files():
    """{VA: closure_file} of the first record of each VA that has one."""
    out = {}
    for _, r in rows():
        if r.get("closure_file"):
            out.setdefault(r["va"], r["closure_file"])
    return out


@functools.lru_cache(maxsize=None)
def closure_members(va):
    """The functions a snapdiff-proven record built beyond its direct callees (closure_file: the indirect targets its
    replays reached, vtable methods that no direct CALL names), so the layer holds what the proof ran. A record without
    the field has none."""
    if va not in closure_files():
        return frozenset()
    with open(os.path.join(HERE, closure_files()[va])) as g:
        return frozenset(json.load(g)["members"])


@functools.lru_cache(maxsize=None)
def bounded_roots():
    """The records proven by a capture-bounded closure (snapdiff --bounded; results field `bounded`): a call or tail jump the
    replays never entered stays a loud abort there, so neither the tail-target walk nor the silent-tail lint applies to them."""
    return frozenset(r["va"] for _, r in rows() if r.get("bounded"))


@functools.lru_cache(maxsize=None)
def recorded_vas():
    """Every VA a results set records bit-exact (diffed): proven standalone, so any layer function may link it (owner
    ruling 01-11-26, Main: a callee recorded in a proven set is not an OUT-OF-SET gap, whichever set the caller was proven
    in). A callee only a closure holds (never recorded) stays a gap: it was never proven standalone."""
    return frozenset(va for va, _, diffed, _ in records() if diffed)


universe_of = functools.lru_cache(maxsize=None)(driver.universe_of)


def link_universe(universe, members):
    """The callees a translation may link: the set's own universe, the closure its proof built, and every recorded
    function."""
    return universe | members | recorded_vas()


def context(name, va, image):
    """Spec, stub map and universe that a diff run of va in set name translates under."""
    sdir = spec_dir(name)
    spec, _ = driver.load_spec(sdir, va)
    if spec is None:
        raise SystemExit("gen_translated: no spec for %s in %s" % (va, name))
    stubs = driver.MODEL_MAP
    base = universe_of(sdir)
    tails = None if va in bounded_roots() else base
    universe = base | set(driver.runnable_extra(spec, image, universe=tails)[0])
    return spec, stubs, universe


class Asked:
    """A universe that remembers which callees the translator asked it for."""

    def __init__(self, universe):
        self.universe, self.asked = universe, set()

    def __contains__(self, va):
        self.asked.add(va)
        return va in self.universe


_TRANSLATED = {}  # VA -> (the callees its translation asks for, {the ones the universe holds: text})


def translate(va, image, stubs, universe):
    """The text of va under universe. The translator reads the universe only as `callee in universe`, for the callees the
    function's own instructions name, so two universes that hold the same ones give the same text: a closure member shared
    by hundreds of roots is translated once per distinct answer, not once per root. (stubs is one table: driver.MODEL_MAP.)"""
    if va in _TRANSLATED:
        asked, texts = _TRANSLATED[va]
        text = texts.get(asked & universe)
        if text is not None:
            return text
    seen = Asked(universe)
    src, _ = driver.translate_one(va, "", image, seen, stubs=stubs)
    if src is None:
        raise SystemExit("gen_translated: %s does not translate" % va)
    text = "\n".join(src) + "\n"
    asked, texts = _TRANSLATED.setdefault(va, (frozenset(seen.asked), {}))
    if asked != seen.asked:
        raise SystemExit("gen_translated: %s asks for different callees under different universes" % va)
    texts[asked & universe] = text
    return text

# Markers the translator emits where a callee is outside the set's universe (not the runtime-dispatch fallback,
# which every indirect call carries).
GAP_MARKERS = ("/*OUT-OF-SET CALL ", "OUT-OF-RANGE JMP")


def gap_count(text):
    return sum(text.count(m) for m in GAP_MARKERS)


def linked_callees(text):
    return len(set(CALLEE.findall(text)))


def choose_variant(old, new):
    """Two translations of one function under different sets' universes: the one with fewer gaps (a callee one set lacks
    becomes an abort there; the layer keeps the variant that links more of what PES runs). With as many gaps, the one that
    links fewer callees: a set whose universe holds a tail target the other lacks keeps the call behind a trap (a path the
    other set's recorded cases never took), and linking it would pull that target's whole closure into every set holding the
    function. None when they differ with as many gaps and as many links: a real conflict."""
    a, b = gap_count(old), gap_count(new)
    if a != b:
        return new if b < a else old
    la, lb = linked_callees(old), linked_callees(new)
    return new if lb < la else old if la < lb else None


TAIL_GAP = re.compile(r"OUT-OF-RANGE JMP (0x[0-9A-Fa-f]+)")


def silent_tail_sites(members, exempt=frozenset()):
    """Refuse a layer holding a tail jump into the image's code that the layer does not translate: PES continues there,
    the layer only aborts (xlate emits pes_dispatch_missing), and the closure walk should have pulled the target in.
    A target outside the code range is dead decode noise (a jmp after a ret into no image address) and stays an abort.
    exempt: the members of a capture-bounded closure (bounded_roots), whose unentered tail targets are loud aborts by design."""
    bad = ["%s: jmp %s" % (va, t) for va, m in sorted(members.items()) if va not in exempt
           for t in TAIL_GAP.findall(m["raw"]) if driver.CODE_LO <= int(t, 16) < driver.CODE_HI]
    if bad:
        raise SystemExit("gen_translated: %d tail jump(s) into code the layer does not hold:\n  %s"
                         % (len(bad), "\n  ".join(bad[:30])))


# Functions whose only unhandled instructions are decode noise: linear decode runs past the function's last reachable
# ret/int3 into data, and the noise (FADD/FILD/FDIV/OUT/OUTSD) has no label any reachable branch targets.
UNHANDLED_DEAD_NOISE = {
    "0x140480030": "FADD/FILD/OUT after the cold path's final int3 (labels L_1404803A9..C5 end in traps)",
    "0x1404B6ED0": "FDIV/OUTSD after the unconditional goto L_1404B74FF, behind no reached label",
    "0x140721800": "IRETD/CMPSD after the unconditional goto L_1407231E2 (kick chooser closure): the labels L_140723290..L_14072329C "
                   "are reached only by conditional jumps inside the noise itself, so no reachable branch lands there",
    "0x1405EC600": "POP/RETF/ADD after the final unconditional goto L_1405ED02B (0x1405ED1ED JMP), behind no label",
    "0x1407AD150": "OUT/RETF/XLATB at 0x1407ADF9C..0x1407ADFC2, after the final unconditional JMP 0x1407ADEC2 and its NOP pad (no branch before 0x1407ADF99 targets it; the one indirect JMP is a table in the image's data)",
    "0x140706350": "FILD/FIMUL/OUT/OUTSB at 0x140707E94..0x140707EDC, after the final unconditional JMP 0x140706DEA (0x140707E8D) and its NOP: the function's switch table (4-byte entries) is data, and the only branches in that range target other bytes of the same noise (capstone scan of 0x140706350..0x140707EE0); in the generated text L_140707EA8..L_140707F4F follow goto L_140706DEA with no label between, and every goto into them sits inside the same block (the closure's 12 real proof calls are bit-exact)",
}


def silent_unhandled_sites(members):
    """Refuse a layer holding an instruction xlate has no semantics for. It was a silent no-op: the FixDemo camera
    constructor's registry find hashed with PMOVSXBD/PMULLD, got the wrong hash and missed (ProcCamera3). xlate now
    emits a trap for it; here the generation fails, so a missing instruction is found at translate time, not by a proof
    that happens to execute it. UNHANDLED_DEAD_NOISE lists the functions where the only ones are unreachable decode noise."""
    bad = ["%s: %s" % (va, ", ".join(sorted(set(re.findall(r"/\*UNHANDLED(?:-VEC)? ([A-Za-z0-9_]+)", m["raw"])))))
           for va, m in sorted(members.items()) if "/*UNHANDLED" in m["raw"] and va not in UNHANDLED_DEAD_NOISE]
    if bad:
        raise SystemExit("gen_translated: %d function(s) hold instructions the translator does not implement:\n  %s"
                         % (len(bad), "\n  ".join(bad[:30])))



def subsystem_of(spec, name):
    # The subsystem names a layer directory: any run of characters outside [a-z0-9_] becomes one '_' (the ledger's
    # "out: career" made `out:_career`, which Make and Windows paths refuse, and "out: save/load" nested a directory).
    return re.sub(r"[^a-z0-9_]+", "_", (spec.get("subsystem") or name).lower()).strip("_")


def ponytails():
    """{VA: (parent VA, note)} for the closure members that a results row proves through its parent's snapdiff (the row field
    `parent`, the note in `ponytail`). They are not recorded bit-exact on their own: the parent's replay ran them."""
    out = {r["va"]: (r["parent"], r.get("ponytail", "")) for _, r in rows() if r.get("parent")}
    for va, (parent, _) in out.items():
        if va not in closure_members(parent):
            raise SystemExit("gen_translated: %s is not in the closure of its parent %s" % (va, parent))
    return out


def build(image):
    """{VA: member} for the whole layer; member = raw text, recorded flag, subsystem, harness status."""
    recs = records()
    bit = [(va, name) for va, name, diffed, _ in recs if diffed]
    bit_vas = {va for va, _ in bit}
    sub_of, status = {}, {}
    for va, name in bit:
        if va not in sub_of:
            spec, _ = driver.load_spec(spec_dir(name), va)
            sub_of[va] = subsystem_of(spec, name)
    for va, _, diffed, fc in recs:
        status.setdefault(va, "bit-exact" if diffed else (fc or "not diffed"))
    parents = ponytails()
    for va, (parent, _) in parents.items():
        status[va] = "proved by parent %s" % parent
    # Each recorded function's closure (itself plus the callees it links), translated once.
    texts, closure_of, conflicts = {}, {}, []
    for va, name in bit:
        _, stubs, universe = context(name, va, image)
        # The root's indirect targets are in its universe: a tail jump between them is a direct jump, not an out-of-set gap.
        universe = universe | set(INDIRECT_EDGES.get(va, ()))
        members = closure_members(va)
        universe = link_universe(universe, members)
        queue, seen = [va] + sorted(members - {va} - NATIVE_VAS), {va} | (members - NATIVE_VAS)
        while queue:
            cur = queue.pop(0)
            text = translate(cur, image, stubs, universe)
            old = texts.get(cur)
            if old is not None and old != text:
                # Sets translate under their own universes: a callee one set lacks becomes a gap there.
                pick = choose_variant(old, text)
                if pick is None:
                    conflicts.append("%s translates differently under %s (%d gaps in both; first set %s)"
                                     % (cur, name, gap_count(text), sub_of.get(cur, "closure")))
                else:
                    texts[cur] = pick
            texts.setdefault(cur, text)
            for cv in [("0x" + c.upper()) for c in CALLEE.findall(text)] + list(INDIRECT_EDGES.get(cur, ())):
                # An indirect edge names its target (the table's resolved VA): it joins the closure whatever the set's universe holds.
                if cv != cur and (cv in universe or cv in INDIRECT_EDGES.get(cur, ())) and cv not in seen and cv not in NATIVE_VAS:
                    seen.add(cv)
                    queue.append(cv)
        # A root recorded in two sets (0x14092ED30: trapaction's counter B and press's manthink) is walked once per set; its layer text
        # is one variant (choose_variant), whose callees may come from either set's universe, so the root keeps every walk's members.
        closure_of[va] = closure_of.get(va, set()) | seen
    if conflicts:
        raise SystemExit("gen_translated: %d conflicts:\n  %s" % (len(conflicts), "\n  ".join(conflicts[:30])))
    # Never ship a callee the harness recorded as mistranslated: a recorded function whose closure reaches one is left
    # out of the layer (listed), though its own diff passed, since its cases never took the callee's bad path.
    bad = {v for v in texts if v not in bit_vas and status.get(v) == "translator bug"}
    held = sorted(va for va, _ in bit if closure_of[va] & bad)
    for va in held:
        print("gen_translated: held out %s: its closure reaches a mistranslated callee (%s)"
              % (va, " ".join(sorted(closure_of[va] & bad))))
    # lint() refuses a committed function that reads a read-only image address live (the GF runtime maps no image there).
    # A root whose closure reaches one is left out (listed) until its table is declared in ro_tables.json.
    reads_ro = {f for f, _, _ in xlate.live_reads({v: r for v, r in xlate.LIVE_RO.items()
                                                  if v in set().union(*(closure_of[va] for va, _ in bit))})}
    held_ro = sorted(va for va, _ in bit if closure_of[va] & reads_ro and va not in held)
    for va in held_ro:
        print("gen_translated: held out %s: its closure reads a read-only image table live (%s; declare it in ro_tables.json)"
              % (va, " ".join(sorted(closure_of[va] & reads_ro))))
    held = sorted(set(held) | set(held_ro))
    members = {}
    for va, _ in bit:
        if va in held:
            continue
        for cur in closure_of[va]:
            members.setdefault(cur, {"raw": texts[cur], "recorded": cur in bit_vas,
                                     "sub": sub_of.get(cur, CLOSURE), "status": status.get(cur, "no record"),
                                     "ponytail": parents.get(cur, (None, ""))[1]})
    for cur, m in members.items():
        for c in CALLEE.findall(m["raw"]):
            if "0x" + c.upper() not in members and "0x" + c.upper() != cur:
                raise SystemExit("gen_translated: %s calls %s, which is not committed" % (cur, c))
    bounded = bounded_roots()
    silent_tail_sites(members, {v for root in bounded for v in closure_of.get(root, ())})
    silent_unhandled_sites(members)
    return members


OPEN_JUMP = re.compile(r"UNRESOLVED JMP|target is not an instruction of this body")
NEVER_TRANSLATED = frozenset(driver.MODEL_MAP) | NATIVE_VAS  # answered by a model or by GF's own service


LEA_RIP = re.compile(rb"[\x48\x4c]\x8d[\x05\x0d\x15\x1d\x25\x2d\x35\x3d]")  # lea r64, [rip + disp32]


def taken_functions(image, va):
    """The functions whose address va's code takes: a `lea` of a function, or of a table of them (a vtable: its run of code addresses).
    They are what its indirect calls, and those of the objects it builds, can reach. The bytes are matched, not decoded: a match inside
    another instruction at worst names one function more."""
    img, entries, out = xlate.Image(image), xlate.pdata_of(image), set()
    for begin, end in entries.ranges_of(va) or []:
        code = bytes(img.read(begin, end - begin))
        for m in LEA_RIP.finditer(code, 0, len(code) - 4):
            at = begin + m.end() + 4
            target = at + int.from_bytes(code[m.end():m.end() + 4], "little", signed=True)
            # The protector splits an address in two (`lea rax, [rip + d]; lea rax, [rax + d2]`, 144082DC1): the sum is it.
            add, reg = code[m.end() + 4:m.end() + 11], code[m.end() - 1] >> 3 & 7
            if len(add) == 7 and add[0] & 0xF8 == 0x48 and add[1] == 0x8D and add[2] == 0x80 | reg << 3 | reg:
                target += int.from_bytes(add[3:], "little", signed=True)
            if driver.CODE_LO <= target < driver.CODE_HI:
                if entries.is_boundary(target):  # a leaf has no .pdata entry (0x1406479C0, passed as a comparator)
                    out.add(target)
            while driver.CODE_HI <= target <= xlate.BASE + img.size - 8 and target % 8 == 0:
                entry = int.from_bytes(img.read(target, 8), "little")
                if not driver.CODE_LO <= entry < driver.CODE_HI:
                    break
                out.add(entry)
                target += 8
    return out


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


# What a captured frame entered that the walk does not reach: a function or a label, or a data slot whose whole run of
# code pointers is taken (a vtable of an object built by code outside the walked set).
OBSERVED = (
    "0x141AEBC50",  # slot 1 of the vtable 0x142AB9188 (clippush pid2108145/seq5017, ringw2 pid861979/seq7321)
    # the four wrappers of the listener dispatch: no pointer to them is in the image
    "0x141B4F930", "0x141B4C770", "0x141B4CEA0", "0x141B500F0",
    "0x140435EF0", "0x140435B30",  # no pointer to them is in the image
    "0x1400C15B0", "0x1400C1660", "0x1400C18C0",  # slots 0x1429B9DB8..0x1429B9E00, which no code addresses
    # labels inside split bodies (1400BD5C0, 1400BCB66, 14008D680), entered through pointers
    "0x1400BD605", "0x1400BCBC8", "0x1400BCB66", "0x1400BCC0F", "0x14008D6AA",
    # the vtables of 140A14280 140A141C0 140A13FA0 140A13D20 140A13BC0 140A13A00 140A13750 (reached from 140A0D190)
    "0x142640660", "0x1426406B0", "0x1426407A0", "0x1426407C8", "0x142640840", "0x142640818", "0x1426408B8",
    "0x142597020",  # the vtable of 14041E2B0, built by 14041E1B0
    # methods of vtables whose constructors only a taken address reaches, and a taken address is followed once
    "0x1420D3310", "0x1420D5BE0", "0x1420E1E40",
    "0x140BFD5C0",  # a method many vtables share
)


def observed(image):
    img, entries = xlate.Image(image), xlate.pdata_of(image)
    out = set()
    for va in OBSERVED:
        at = int(va, 16)
        out |= {"0x%X" % t for t in pointer_run(img, entries, at)} if at >= driver.CODE_HI else {va}
    return out


def whole(image):
    """({VA: member}, report lines) for the committed layer, the ledger's in-scope functions, everything they reach by a direct call or a
    tail jump, the functions whose address all of those take, and what these reach, translated under one universe that holds all of them.
    ponytail: a taken address is followed once, not from the functions it adds: without that limit the engine's own classes come in
    (14,000 more). native_replay.py names what a run reaches past it: add it to OBSERVED.
    No proof is implied: these are the functions a frame can reach, so that
    native_replay.py can check them against PES and a run finds every missing piece of state at once, not one function at a time."""
    with open(os.path.join(driver.REPO, "tools", "dev", "ledger", "universe.json")) as f:
        universe = json.load(f)["functions"]
    # A function's entry may only jump to its body, which the packer moved to its own section.
    spans = [(driver.CODE_LO, driver.CODE_HI)] + xlate.COMPUTED_RET_RANGES
    entries, image_file = xlate.pdata_of(image), xlate.Image(image)
    todo = ["0x" + f[-len("140000000.cpp"):-len(".cpp")] for f in glob.glob(os.path.join(ROOT, "*", "pes_fn_*.cpp"))]
    todo += ["0x" + va.upper() for va, row in universe.items() if row.get("scope") == "in"]
    called = observed(image)
    todo += called
    held, undecoded, split, scanned = set(), set(), set(), set()
    followed = False
    while todo:
        while todo:
            va = todo.pop()
            if va in held or va in undecoded or va in NEVER_TRANSLATED:
                continue
            # Conditional tail jumps count in the plain code only: the packer's bodies are full of opaque branches into data.
            plain = int(va, 16) < driver.CODE_HI
            calls = (driver.direct_transfers.__wrapped__ if va in split else driver.direct_transfers)(image, va, conditional=plain)
            if not plain:  # but one to a plain function after int3 padding is a real tail call (to the thunk 140E4ABF0)
                calls = calls + tuple(c for c in driver.direct_transfers(image, va, conditional=True) or ()
                                      if c[0] in xlate.CCMAP and driver.CODE_LO <= c[1] < driver.CODE_HI
                                      and entries.is_boundary(c[1]) and image_file.read(c[1] - 1, 1) == b"\xCC")
            if not calls and not xlate.capstone_decode(image, int(va, 16)):
                undecoded.add(va)  # an address that starts no function: a bad universe row, or a jump into data behind a dead end
                continue
            held.add(va)
            for mnemonic, t, own in calls:
                if (mnemonic == "CALL" or not own) and any(lo <= t < hi for lo, hi in spans):
                    todo.append("0x%X" % t)
                    if mnemonic == "CALL":
                        called.add("0x%X" % t)
        # What a call names, or a table of functions, starts a function, whatever the code before it looks like (pdata joins an entry to
        # the one its padding runs into, unless the start is known): both are walked again with the start known.
        starts = {int(va, 16) for va in undecoded & called} & set(entries.ends) - pdata.known_starts()
        split = {"0x%X" % va for start in starts for va in (start, entries.containing(start))}
        pdata.KNOWN = pdata.known_starts() | starts
        entries.forget_joins()
        held -= split
        undecoded -= split
        todo = sorted(split)
        if not todo:
            # Taken addresses once; the data tables of everything held, until they name nothing new.
            found = set()
            if not followed:
                followed = True
                found = {"0x%X" % t for va in held for t in taken_functions(image, int(va, 16))}
            found |= {"0x%X" % t for va in held - scanned for t in data_targets(image, int(va, 16))}
            scanned |= held
            called |= found
            todo = sorted(found - held - undecoded)
        if not todo:
            # A jump into the middle of a body: translated as that body, entered at the label.
            labels = {va for va in undecoded if xlate.body_holding(image, int(va, 16))}
            undecoded -= labels
            held |= labels
            todo = sorted({"0x%X" % entries.containing(int(va, 16)) for va in labels} - held - undecoded)
    members, failed = {}, {}
    for va in sorted(held):
        try:
            members[va] = {"raw": translate(va, image, driver.MODEL_MAP, held), "recorded": False,
                           "sub": subsystem_of(universe.get(va[2:]) or {}, "reached"), "status": "whole-scope pass", "ponytail": ""}
        except Exception as e:  # noqa: BLE001 - one function's failure is a line of the report
            failed[va] = repr(e)[:160]
    texts = {va: m["raw"] for va, m in members.items()}
    gaps = {t for text in texts.values() for t in re.findall(r"OUT-OF-(?:RANGE (?:JMP|JCC)|SET CALL) (0x[0-9A-F]+)", text)}
    reads = xlate.live_reads({va: r for va, r in xlate.LIVE_RO.items() if va in members})
    report = ["%d functions translated (%d recorded bit-exact), %d failed, %d addresses that start no function"
              % (len(members), len(recorded_vas() & set(members)), len(failed), len(undecoded)),
              "%d with an instruction that has no semantics" % sum("/*UNHANDLED" in t for t in texts.values()),
              "%d with a jump the switch analysis could not resolve" % sum(bool(OPEN_JUMP.search(t)) for t in texts.values()),
              "%d call or jump targets outside plain code: %s" % (len(gaps), " ".join(sorted(gaps)[:12])),
              "%d reads of a read-only image table no bake serves, in %d functions" % (len(reads), len({f for f, _, _ in reads})),
              "%d indirect call or jump sites answered by the dispatch table at run time" % sum(t.count("pes_dispatch_lookup(_t)") for t in texts.values())]
    return members, report + ["FAILED %s %s" % x for x in sorted(failed.items())[:20]]


def lint(members):
    """Fail loudly on a committed function that reads a read-only image address live: the GF runtime maps no image there,
    so the read returns 0, while the harness maps the image flat and its diffs stay bit-exact. The translator must bake
    every such read (a guard-bounded window, a switch table, or a declared table in ro_tables.json)."""
    bad = xlate.live_reads({va: r for va, r in xlate.LIVE_RO.items() if va in members})
    if bad:
        raise SystemExit("gen_translated: %d live read(s) of a read-only image address (declare the table in ro_tables.json "
                         "or teach xlate to bake it):\n  %s"
                         % (len(bad), "\n  ".join("function %s site 0x%X reads image 0x%X" % b for b in bad)))


def member_text(va, m):
    if m["recorded"]:
        return m["raw"]
    head = ("// Closure member: a direct callee of recorded functions, committed so they link. "
            "Harness record: %s. Not recorded bit-exact on its own.\n" % m["status"])
    if m["ponytail"]:
        head += "// ponytail: %s\n" % m["ponytail"]
    return head + m["raw"]


def layer_files(members):
    """{relative path: text} for the whole committed layer."""
    files = {}
    vas = sorted(members)
    for va in vas:
        m = members[va]
        files[os.path.join(m["sub"], "pes_fn_%s.cpp" % va[2:])] = member_text(va, m)
    head = ["// Generated by tools/dev/translate/gen_translated.py from the bit-exact records. Do not edit.",
            "// Declares every committed translated function (PES VA -> pes_fn_<VA>).",
            "#pragma once",
            "struct PesState;"]
    files["translated.hpp"] = "\n".join(head + ["void pes_fn_%s(PesState& s);" % va[2:] for va in vas]) + "\n"
    files["pes_dispatch_gen.cpp"] = gen_dispatch.text(vas, gen_dispatch.natives())
    return files


def write_layer(root, files):
    for old in glob.glob(os.path.join(root, "*", "pes_fn_*.cpp")):
        os.remove(old)
    for rel, text in files.items():
        path = os.path.join(root, rel)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w") as f:
            f.write(text)
    for d in glob.glob(os.path.join(root, "*")):
        if os.path.isdir(d) and not os.listdir(d):
            os.rmdir(d)


def untracked(root, rels):
    """The generated files git does not track. --check compares the disk, so a file the regeneration wrote but the commit
    never added passes in that worktree while a checkout of the commit cannot link (MergeLane2 merge 4425ef0f left seven
    pes_fn_* untracked). Outside a git checkout (an exported tree) there is nothing to compare against."""
    proc = subprocess.run(["git", "ls-files", "-z", "--", "."], cwd=root, capture_output=True)
    if proc.returncode != 0:
        if b"not a git repository" in proc.stderr:
            return []
        raise SystemExit("gen_translated: git ls-files failed in %s: %s" % (root, proc.stderr.decode().strip()))
    tracked = set(proc.stdout.decode().split("\0")) - {""}
    return sorted(rel for rel in rels if rel not in tracked)


def check_layer(root, files):
    """Drift lines: a committed file that differs, is missing, is unexpected, or exists on disk without being tracked."""
    drift = []
    have = {os.path.relpath(p, root) for p in glob.glob(os.path.join(root, "*", "pes_fn_*.cpp"))}
    present = []
    for rel, text in sorted(files.items()):
        path = os.path.join(root, rel)
        if not os.path.exists(path):
            drift.append("missing %s" % rel)
            continue
        present.append(rel)
        with open(path) as f:
            cur = f.read()
        if cur == text or HAND_REFINED in "".join(cur.splitlines(True)[:3]):
            continue
        drift.append("differs %s" % rel)
    drift += ["unexpected %s" % rel for rel in sorted(have - set(files))]
    drift += ["untracked %s" % rel for rel in untracked(root, present)]
    return drift


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--image", required=True)
    ap.add_argument("--root", default=ROOT)
    ap.add_argument("--check", action="store_true",
                    help="regenerate in memory and fail on any drift from the committed layer")
    ap.add_argument("--whole", metavar="DIR", help="translate everything in scope into DIR and report what is left open")
    args = ap.parse_args()
    if args.whole:
        members, report = whole(args.image)
        write_layer(args.whole, layer_files(members))
        print("\n".join(report))
        return 0
    members = build(args.image)
    lint(members)
    files = layer_files(members)
    recorded = sum(1 for m in members.values() if m["recorded"])
    summary = "%d functions (%d recorded bit-exact, %d closure)" % (
        len(members), recorded, len(members) - recorded)
    if args.check:
        drift = check_layer(args.root, files)
        for line in drift[:40]:
            print(line)
        if drift:
            print("gen_translated --check: %d drift(s) from the image; %s" % (len(drift), summary))
            return 1
        print("gen_translated --check: %s regenerate byte-identical" % summary)
        return 0
    write_layer(args.root, files)
    print("gen_translated: wrote %s to %s" % (summary, args.root))
    return 0


if __name__ == "__main__":
    sys.exit(main())
