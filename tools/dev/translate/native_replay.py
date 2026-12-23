#!/usr/bin/env python3
"""native_replay.py: check the translated layer against PES's own code, running natively on a capture's memory.

A rendezvous capture holds the whole process, so its pages are mapped at their own addresses and the captured thread carries on from
its recorded registers: PES's real machine code on the real CPU (native_replay.cpp). `check` steps through that run once and tests every
function of the layer it enters, from the exact state PES gave it. One capture of a frame's root therefore tests its whole subtree; the
emulator proofs (snapdiff.py) replayed one function at a time, with import models, at about 0.4 s a call.

Usage: native_replay.py check   CAPTURE --lib LIBPESTRANSLATED [--per N] [--job]   test each entered function N times
       native_replay.py run     CAPTURE [--job]                                     run the call, write native_writes.txt
       native_replay.py frame   CAPTURE --next LATER [--frames N]                   run N frames, compare with the capture N frames later
       native_replay.py cpp     CAPTURE [--frames N]                                run N frames as PES's code and as the layer, compare all memory
       native_replay.py watch   CAPTURE --word VA...                                name the instructions that write these words
       native_replay.py stack   CAPTURE                                             the captured thread's frames
  --set VA=VALUE... (run, frame, watch): 4-byte words changed before the run, for a state no capture holds.
  CAPTURE: a live2/pid*/seq* directory; a packed or archived one is unpacked into --work (sparse, about 2 GB) and removed afterwards.
  --job: run on to the end of the frame job that made the call (FRAME_JOB's return), not only to the call's own return.
Results of `check` (--out, JSON): per function its entries, comparisons, first difference and block coverage; and the functions the run
entered that the layer does not hold. A run may end at a system call (`STOP`): the thread went to wait, and what ran before it counts.
"""
import argparse
import glob
import hashlib
import json
import os
import re
import shutil
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import driver  # noqa: E402
import frame_trace as ft  # noqa: E402
import full_snapshot as fs  # noqa: E402
import stubs  # noqa: E402
import xlate  # noqa: E402

RUNNER_CPP = os.path.join(HERE, "native_replay.cpp")
PAGE = 0x1000
# Every per-frame object (match::Player, match::Sub, the referee, the analyze and replay listeners) is stepped by a job of the worker
# loop 0x141B376D0, which calls the listener dispatch 0x141B4F930. This is the return address of the listener call in it: the job is done.
FRAME_JOB = 0x141B4FA71
# PES's whole frame (cobra::kernel's job graph, "run one frame"): called once a frame by the logic driver thread with the workers asleep.
# rcx is the graph. Its word at +0x78 is the graph's own single-thread switch: 0 makes the calling thread drain every job itself
# (0x141B66DB0 with ebp = 0). It still signals the workers and waits for the drained graph: those three wrappers of the system's
# events and semaphores answer "done" (0, their success) here, where no other thread exists.
GRAPH_RUN, GRAPH_WORKERS = 0x141B4F730, 0x78
THREAD_SIGNALS = (0x1423D90E0, 0x141B38A10, 0x141B37E50)  # wait, signal, signal
RETURN_ZERO = 0x90C3C031  # xor eax, eax; ret; nop
# 0x14195D010 waits until the renderer has read a pose buffer (its reader count at +0x2C). No renderer runs here, so the count is taken to 0
# where the renderer would have: `and dword [rbx+0x2C], 0; jmp 0x14195D063`. native_replay.cpp does the same before the layer's own copy.
POSE_IS_READ = ((0x14195D03E, 0x002C6383), (0x14195D042, 0x661E1FEB))
GFX_ALLOCATOR = 0x141957C50
# Listeners of the frame that talk to the system and hold no part of the match (step3-frame registry): online client, sound, task
# manager. Their jobs return at once in a replayed frame.
SKIPPED_LISTENERS = (0x141217400, 0x14147F6D0, 0x14149B870)
# RtlEnterCriticalSection and RtlLeaveCriticalSection behind PES's lock wrappers: the layer's models leave the lock's own words alone
# (import_stubs.json: one thread, nothing waits), so these two differ from the system's by design.
LOCK_WRAPPERS = {"0x1403FF430", "0x1403FF490"}


def unpack(capture, work):
    """The directory holding CAPTURE's index, call and memory, in full; a packed mem.bin is unpacked under work."""
    full = os.path.join(capture, "mem.bin")
    index = json.load(open(os.path.join(capture, "index.json")))
    if os.path.exists(full) and "slim" not in index:
        return capture, False
    os.makedirs(work, exist_ok=True)
    for name in ("call.bin", "index.json"):
        shutil.copy(os.path.join(capture, name), work)
    subprocess.run(["zstd", "-q", "-d", "-T1", "--sparse", "-f", "-o", os.path.join(work, "mem.bin"),
                    os.path.realpath(full + ".zst")], check=True)
    return work, True


def hooks_of(capture):
    for d in (capture, os.path.dirname(os.path.realpath(capture)), os.path.dirname(os.path.abspath(capture))):
        if os.path.exists(os.path.join(d, "hooks.cfg")):
            return ft.hook_bytes(os.path.join(d, "hooks.cfg"))
    return {}


def write_inputs(d, image):
    """native_maps.txt (the pages: from the capture, or the game's code from the image file, which holds no hook patches) and
    native_ctx.bin (the call's registers)."""
    sm = fs.SnapMem(d, image=image)
    runs = []
    for m in sorted(sm.index["mappings"], key=lambda m: m["va"]):
        for page in range(m["va"], m["va"] + m["size"], PAGE):
            rva = page - fs.IMAGE_BASE
            if 0 <= rva < sm.image.size_of_image and rva not in fs.UNSERVABLE_RVA and sm.image.is_code(rva):
                src, off = 1, rva
            elif sm._captured_page(page):
                src, off = 0, m["off"] + page - m["va"]
            elif sm._served(page):
                src, off = 1, rva
            else:
                continue
            if runs and runs[-1][3] == src and runs[-1][0] + runs[-1][1] == page and runs[-1][2] + runs[-1][1] == off:
                runs[-1][1] += PAGE
            else:
                runs.append([page, PAGE, off, src])
    with open(os.path.join(d, "native_maps.txt"), "w") as f:
        f.writelines("%x %x %x %d\n" % tuple(r) for r in runs)
    c = ft.load_recorded_call(d)
    with open(os.path.join(d, "native_ctx.bin"), "wb") as f:
        f.write(struct.pack("<5Q", c["entry"], c["ret"], c["teb"], c["flags"], c["mxcsr"]))
        f.write(struct.pack("<16Q", *[c["gpr"][r] for r in ft.GPR_ORDER]) + b"".join(x.to_bytes(16, "little") for x in c["xmm"]))
    return sm, c


def frames(sm, call, image):
    """[(stack slot, return address, function)] of the captured thread, innermost first: the words a CALL precedes."""
    pd, out = xlate.pdata_of(image), []
    base = sm.u64(call["teb"] + 8)
    for slot in range(call["gpr"]["rsp"], base, 8):
        va = sm.u64(slot)
        if va is None or not (driver.CODE_LO <= va < driver.CODE_HI or xlate.COMPUTED_RET_RANGES[0][0] <= va < xlate.COMPUTED_RET_RANGES[0][1]):
            continue
        b = sm.read(va - 7, 7)
        if b and (b[2] == 0xE8 or any(b[7 - n:][k] == 0xFF and (b[7 - n:][k + 1] >> 3) & 7 == 2 for n in (2, 3, 4, 6, 7)
                                      for k in (0, 1) if len(b[7 - n:]) > k + 1 and (k == 0 or b[7 - n:][0] & 0xF0 == 0x40))):
            out.append((slot, va, pd.containing(va)))
    return out


def build_runner(lib, out_dir, cxx):
    """The runner linked with the translated library. Its name holds which library, runner and headers it was built from, so a run never
    uses one built from others (a file older than the program is not the file the program was built from)."""
    os.makedirs(out_dir, exist_ok=True)
    inputs = [lib, RUNNER_CPP] + sorted(glob.glob(os.path.join(driver.TRANSLATED_DIR, "pes_*.[hi]*")))
    stats = [(os.path.realpath(p), os.stat(p).st_mtime_ns, os.stat(p).st_size) for p in inputs]
    exe = os.path.join(out_dir, "native_replay-" + hashlib.sha1(repr((cxx, stats)).encode()).hexdigest()[:12])
    if not os.path.exists(exe):
        for old in glob.glob(os.path.join(out_dir, "native_replay-*")):
            os.remove(old)
        subprocess.run([cxx, "-std=c++20", "-O1", "-static-pie", "-fPIE", "-I", driver.TRANSLATED_DIR, "-o", exe, RUNNER_CPP,
                        "-Wl,--wrap=_Z19pes_dispatch_lookupm", "-Wl,--wrap=_Z16pes_fn_14195D010R8PesState", lib], check=True)
    return exe


def compare_frames(d, first, second, stack):
    """What the replayed frame left (native_writes.txt under d) against PES's next frame. `first` and `second` are the two captures'
    memories, `stack` the replayed thread's stack range. Every byte the replay or PES changed is counted once, by 8-byte word:
    [words both changed to the same value, both changed and differ, only PES changed, only the replay changed], per mapping."""
    ours = {}
    with open(os.path.join(d, "native_writes.txt")) as f:
        for line in f:
            at, value = line.split()
            at = int(at, 16)
            ours.setdefault(at & ~(PAGE - 1), []).append((at & (PAGE - 1), int(value, 16)))
    tally, examples = {}, []
    for m in first.index["mappings"]:
        if "w" not in m["perm"] or m["va"] < stack[1] and stack[0] < m["va"] + m["size"]:
            continue
        for at in range(m["va"], m["va"] + m["size"], PAGE):
            mine = ours.get(at)
            a, b = first.read(at, PAGE), second.read(at, PAGE)
            if a is None or b is None or (a == b and mine is None):
                continue
            left = bytearray(a)
            for off, value in mine or ():
                left[off] = value
            row = tally.setdefault(m["va"], [0, 0, 0, 0])
            for i, (before, pes, ran) in enumerate(zip(memoryview(a).cast("Q"), memoryview(b).cast("Q"), memoryview(left).cast("Q"))):
                if before == pes == ran:
                    continue
                k = 2 if ran == before else 3 if pes == before else 0 if pes == ran else 1
                row[k] += 1
                if k in (1, 3):
                    examples.append((at + 8 * i, before, pes, ran))
    return tally, examples


def compare_layer(d, sm, commands, out):
    """The same frames as PES's code and as the layer: every byte either left changed. Differences go to `out` by 8-byte word."""
    changes = []
    for command, name in zip(commands, ("native_writes.txt", "native_cpp.txt")):
        path = os.path.join(d, name)
        if os.path.exists(path):
            os.remove(path)
        ran = subprocess.run(command, capture_output=True, text=True)
        print(ran.stdout + ran.stderr, end="")
        if not os.path.exists(path):
            return ran.returncode or 1
        with open(path) as f:
            changes.append(dict((int(at, 16), value) for at, value in map(str.split, f)))
    pes, ours = changes
    words = {}
    for at in pes.keys() | ours.keys():
        word = words.setdefault(at & ~7, True)
        if word and pes.get(at) != ours.get(at):
            words[at & ~7] = False
    differ = sorted(at for at, same in words.items() if not same)
    with open(out, "w") as f:
        json.dump({"words": len(words), "differ": ["%#x" % at for at in differ]}, f)
    print("words changed: %d, the layer leaves %d of them as PES does, %d differ" % (len(words), len(words) - len(differ), len(differ)))
    return 1 if differ else 0


def read_check(d, image):
    """The runner's native_check.txt as {"functions": {VA: {...}}, "absent": [VA, ...]}, with the blocks the run executed."""
    functions, absent, ran = {}, [], []
    with open(os.path.join(d, "native_check.txt")) as f:
        for line in f:
            p = line.rstrip("\n").split(" ", 6)
            if p[0] == "F":
                functions["0x%X" % int(p[1], 16)] = {"entered": int(p[2]), "checked": int(p[3]), "same": int(p[4]), "scratch": int(p[5]),
                                                     "difference": p[6]}
            elif p[0] == "A":
                va = "0x%X" % int(p[1], 16)
                if va not in driver.MODEL_MAP:  # a model answers it
                    absent.append(va)
            else:
                ran.append("0x%X" % int(p[1], 16))
    for va, rt in driver.block_coverage(image, list(functions), ran).items():
        if isinstance(rt, tuple):
            functions[va]["blocks"] = list(rt)
    return {"functions": functions, "absent": absent}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("mode", choices=("check", "run", "stack", "frame", "watch", "cpp"))
    ap.add_argument("capture")
    ap.add_argument("--next", help="frame: the capture N frames later; what the replay leaves is compared with it")
    ap.add_argument("--frames", type=int, default=1, help="run, frame, watch: how often the captured call runs, each on what the last one left")
    ap.add_argument("--word", nargs="*", default=[], help="watch, run: addresses of 8-byte words, hex; run prints them after each frame that changed them")
    ap.add_argument("--from", dest="first", type=int, default=1, help="watch, check: the first frame that is stepped (check: the only one); the ones before it "
                                                                        "run at full speed")
    ap.add_argument("--set", nargs="*", default=[], help="ADDRESS=VALUE, both hex; FRAME@ADDRESS=VALUE sets it before that frame (decimal, from 1)")
    ap.add_argument("--call", nargs="*", default=[], help="FRAME>FUNCTION,RCX[,XMM1] (or ,*ADDRESS): a call made before that frame (0: before "
                                                          "every one), for what PES does outside it; XMM1 is a float")
    ap.add_argument("--files", help="run: a directory that holds the game's files under their own paths (pesfmt_dump cat PATH writes one); "
                                    "without it PES's file requests are never answered")
    ap.add_argument("--hook", nargs="*", default=[], help="run: functions to break on: every call is counted, the first 12 are printed with their arguments (!VA: every "
                                                          "one); check: the only functions compared")
    ap.add_argument("--image", default=os.environ.get("PES_EXE"))
    ap.add_argument("--lib", help="libpestranslated.a of the build to check")
    ap.add_argument("--per", type=int, default=2, help="comparisons per function")
    ap.add_argument("--job", action="store_true")
    ap.add_argument("--work", default=None, help="scratch directory for a packed capture (default: OUT's directory)")
    ap.add_argument("--out", default="native_check.json")
    ap.add_argument("--cxx", default="g++")
    a = ap.parse_args()
    if not a.image:
        ap.error("--image or PES_EXE")
    if a.mode != "stack" and not a.lib:
        ap.error("--lib")
    if (a.mode == "frame") != bool(a.next):
        ap.error("frame takes --next, and only frame does")
    out_dir = os.path.dirname(os.path.abspath(a.out))
    d, unpacked = unpack(a.capture, a.work or os.path.join(out_dir, "native_capture"))
    try:
        sm, call = write_inputs(d, a.image)
        chain = frames(sm, call, a.image)
        if a.mode == "stack":
            for slot, va, fn in chain:
                print("%#x  returns to %#x in %s" % (slot, va, "%#x" % fn if isinstance(fn, int) else fn))
            return 0
        slot = 0
        if a.job:
            slot = next((s for s, va, _ in chain if va == FRAME_JOB), None)
            if slot is None:
                raise SystemExit("native_replay: the captured call was not made by a frame job")
        with open(os.path.join(d, "native_starts.txt"), "w") as f:
            f.writelines("%x\n" % va for va in sorted(set(xlate.pdata_of(a.image).ends) | {int(v[7:-4], 16) for _, _, fs_ in os.walk(driver.TRANSLATED_DIR)
                                                                                        for v in fs_ if re.match(r"pes_fn_[0-9A-F]+\.cpp$", v)}))
        exe = build_runner(a.lib, os.path.join(out_dir, "native_build"), a.cxx)
        # -R: a fixed layout, so the program never lands on a snapshot range
        poke = ["%x=0" % (call["gpr"]["rcx"] + GRAPH_WORKERS)] + ["%x=%x" % (va, RETURN_ZERO) for va in THREAD_SIGNALS + SKIPPED_LISTENERS] + ["%x=%x" % p for p in POSE_IS_READ] \
            if call["entry"] == GRAPH_RUN else []
        poke += ["BLOCK=%x" % va for va in sorted(stubs.load()[GFX_ALLOCATOR]["blocks"])]
        if a.mode == "cpp":
            return compare_layer(d, sm, [["setarch", "-R", exe, d, a.image, m, "%x" % slot, str(a.frames)] + poke + a.set for m in ("model", "cpp")], a.out)
        ran = subprocess.run(["setarch", "-R", exe, d, a.image, "run" if a.mode == "frame" else a.mode, "%x" % slot,
                              str(a.per if a.mode == "check" else a.frames)] + poke + a.set + ["?" + w for w in a.word] + ["!" + h for h in a.hook] + a.call
                             + (["FILES=" + os.path.abspath(a.files)] if a.files else []) + ["FROM=%d" % a.first], capture_output=True, text=True)
        print(ran.stdout + ran.stderr, end="")
        if a.mode == "frame" and ran.returncode == 0:
            tally, examples = compare_frames(d, sm, fs.SnapMem(a.next, image=a.image), (sm.u64(call["teb"] + 16), sm.u64(call["teb"] + 8)))
            for va, row in sorted(tally.items(), key=lambda kv: -sum(kv[1])):
                print("%#14x  same %8d  differ %8d  only PES %8d  only the replay %8d" % ((va,) + tuple(row)))
            with open(a.out, "w") as f:
                json.dump({"mappings": {"%#x" % va: row for va, row in tally.items()},
                           "differ": [["%#x" % v for v in e] for e in examples]}, f)
            same, differ, pes, ours = (sum(row[k] for row in tally.values()) for k in range(4))
            print("words both changed: %d the same, %d differ; %d only PES changed, %d only the replay" % (same, differ, pes, ours))
            return 0
        if a.mode in ("run", "watch") or ran.returncode:
            return ran.returncode
        doc = read_check(d, a.image)
        doc["capture"] = "/".join(os.path.normpath(a.capture).split(os.sep)[-2:])
        doc["run"] = ran.stdout.splitlines()[0]
        with open(a.out, "w") as f:
            json.dump(doc, f, indent=1)
        bad = {va: r for va, r in doc["functions"].items() if r["checked"] != r["same"] and va not in LOCK_WRAPPERS}
        for va, r in sorted(bad.items()):
            print("DIFFERS %s %d of %d: %s" % (va, r["checked"] - r["same"], r["checked"], r["difference"]))
        # A wrong return value looks like this too (0x1400BC7F0: -4 for an id), and nothing here knows whether a caller reads it.
        for va, r in sorted(doc["functions"].items()):
            if r["scratch"] and r["difference"].startswith("rax") and va not in bad:
                print("RETURNS %s %d of %d: %s" % (va, r["scratch"], r["checked"], r["difference"]))
        blocks = [r["blocks"] for r in doc["functions"].values() if r["checked"] and r["checked"] == r["same"] and "blocks" in r]
        print("%s: %d functions identical (%d of %d blocks run; %d leave another value in an unused rax or xmm0), %d differ, "
              "%d entered but not in the layer %s"
              % (doc["capture"], len(blocks), sum(b[0] for b in blocks), sum(b[1] for b in blocks),
                 sum(bool(r["scratch"]) for r in doc["functions"].values()), len(bad), len(doc["absent"]), " ".join(doc["absent"][:6])))
        return 1 if bad else 0
    finally:
        if unpacked:
            shutil.rmtree(d)


if __name__ == "__main__":
    sys.exit(main())
