#!/usr/bin/env python3
"""The start state of a match program: the memory of your own running PES 2021, taken as it begins a frame.

Usage: sudo python3 take_state.py STATE_DIR PES2021.exe [--pid PID]        PES2021.exe: the running game's own

PES must be up, past its title screen. Every thread gets a hardware breakpoint on the frame function; the thread that reaches it is the
game's own, and all stand still while the memory is read (some seconds). Then PES goes on as if nothing had been. Nothing of PES is
written, neither its memory nor a file. STATE_DIR gets mem.bin (sparse), native_maps.txt, native_ctx.bin and start.txt
(docs/architecture.md, "The start state").
"""
import argparse
import ctypes
import mmap
import os
import signal
import struct
import sys
import tempfile
import time

from dump_image import find_pid
from lay_out import lay_out

IMAGE_BASE = 0x140000000
FRAME = 0x141B4F730  # PES's whole frame, called once a frame by its logic thread; rcx is the job graph
PAGE = 0x1000
CHUNK = 1 << 22
HOST_BASE = 0x7E0000000000  # from here on Linux's own libraries and stacks lie among PES's memory (ranges)
WAIT_S = 20

(PEEKUSER, POKEUSER, CONT, DETACH, GETREGSET, SEIZE, INTERRUPT) = (3, 6, 7, 17, 0x4204, 0x4206, 0x4207)
NT_PRSTATUS, NT_PRFPREG = 1, 2
WALL = 0x40000000
DEBUG_REGISTERS = 848  # offsetof(struct user, u_debugreg)
REGS = ("r15 r14 r13 r12 rbp rbx r11 r10 r9 r8 rax rcx rdx rsi rdi orig_rax rip cs eflags rsp ss fs_base gs_base ds es fs gs").split()
GPRS = ("rax rcx rdx rbx rsp rbp rsi rdi r8 r9 r10 r11 r12 r13 r14 r15").split()  # as x86 numbers them

libc = ctypes.CDLL(None, use_errno=True)
libc.ptrace.argtypes = [ctypes.c_long, ctypes.c_long, ctypes.c_void_p, ctypes.c_void_p]
libc.ptrace.restype = ctypes.c_long


class Iovec(ctypes.Structure):
    _fields_ = [("base", ctypes.c_void_p), ("size", ctypes.c_size_t)]


def ptrace(request, tid, at=0, data=0):
    if libc.ptrace(request, tid, at, data) == -1:
        raise OSError(ctypes.get_errno(), "ptrace %#x of thread %d: %s" % (request, tid, os.strerror(ctypes.get_errno())))


def registers(tid, kind, size):
    buffer = ctypes.create_string_buffer(size)
    vector = Iovec(ctypes.addressof(buffer), size)
    ptrace(GETREGSET, tid, kind, ctypes.addressof(vector))
    return buffer.raw


def general(tid):
    return dict(zip(REGS, struct.unpack("<27Q", registers(tid, NT_PRSTATUS, 27 * 8))))


class Stopped:
    """All threads of a process, stopped as one of them begins `entry`; they go on when the block ends."""

    def __init__(self, pid, entry):
        self.pid, self.entry, self.held, self.running = pid, entry, set(), set()

    def breakpoint(self, tid, on):
        ptrace(POKEUSER, tid, DEBUG_REGISTERS, self.entry if on else 0)
        ptrace(POKEUSER, tid, DEBUG_REGISTERS + 7 * 8, 1 if on else 0)

    def wait(self, tid, deadline):
        """The next stop of thread tid (-1: of any) as (thread, signal, event); None at the deadline."""
        while time.monotonic() < deadline:
            got, status = os.waitpid(tid, WALL | os.WNOHANG)
            if got == 0:
                time.sleep(0.0005)
            elif os.WIFSTOPPED(status):
                self.running.discard(got), self.held.add(got)
                return got, os.WSTOPSIG(status), status >> 16
            else:
                self.running.discard(got), self.held.discard(got)
        return None

    def go(self, tid, sig=0):
        self.held.discard(tid), self.running.add(tid)
        ptrace(CONT, tid, 0, sig)

    def __enter__(self):
        deadline = time.monotonic() + WAIT_S
        try:
            for tid in map(int, os.listdir("/proc/%d/task" % self.pid)):
                ptrace(SEIZE, tid)
                self.running.add(tid)
                ptrace(INTERRUPT, tid)
                if self.wait(tid, deadline) is None:
                    raise SystemExit("take_state: thread %d does not stop" % tid)
                self.breakpoint(tid, True)
                self.go(tid)
            while True:
                stop = self.wait(-1, deadline)
                if stop is None:
                    raise SystemExit("take_state: PES began no frame in %d s. Is it past its title screen?" % WAIT_S)
                tid, sig, event = stop
                if sig == signal.SIGTRAP and not event and general(tid)["rip"] == self.entry:
                    break
                self.go(tid, 0 if event or sig == signal.SIGTRAP else sig)
            self.tid = tid
            self.passed_on = []
            for other in list(self.running):
                ptrace(INTERRUPT, other)
                stop = self.wait(other, deadline)
                if stop and not stop[2] and stop[1] != signal.SIGTRAP:
                    self.passed_on.append(stop)
        except BaseException:
            self.__exit__()
            raise
        return self

    def __exit__(self, *_):
        signals = {tid: sig for tid, sig, _ in getattr(self, "passed_on", [])}
        deadline = time.monotonic() + WAIT_S
        for tid in list(self.running):
            try:
                ptrace(INTERRUPT, tid)
                self.wait(tid, deadline)
            except OSError:
                self.running.discard(tid)  # it ended
        for tid in list(self.held):
            try:
                self.breakpoint(tid, False)
                ptrace(DETACH, tid, 0, signals.get(tid, 0))
            except OSError as e:
                print("take_state:", e, file=sys.stderr)


def ranges(pid):
    """What of the process is PES's: readable memory that is no device's and not Linux's own.

    High up, PES's memory (a reservation of 4 GB) and Linux's libraries lie side by side, and where changes with every start. An unbroken
    stretch with a file or a stack in it is Linux's; PES's has none.
    """
    stretches = []
    with open("/proc/%d/maps" % pid) as f:
        for line in f:
            span, perms, _, _, _, *name = line.split(None, 5)
            begin, end = (int(x, 16) for x in span.split("-"))
            if not stretches or stretches[-1][-1][1] != begin:
                stretches.append([])
            stretches[-1].append((begin, end, perms, name[0].strip() if name else ""))
    for stretch in stretches:
        if stretch[0][0] >= HOST_BASE and any(name for _, _, _, name in stretch):
            continue
        for begin, end, perms, name in stretch:
            if perms[0] == "r" and not name.startswith(("/dev/", "[", "/memfd:", "anon_inode")):
                yield begin, end


def write_memory(pid, laid_path, out):
    """mem.bin and native_maps.txt: runs of (va, size, offset, source), source 3 for pages that are the program's as PES2021.exe lays it."""
    zero, runs, at = bytes(PAGE), [], 0
    with open("/proc/%d/mem" % pid, "rb", 0) as mem, open(laid_path, "rb") as f, open(os.path.join(out, "mem.bin"), "wb") as to:
        program = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
        for begin, end in ranges(pid):
            for start in range(begin, end, CHUNK):
                size = min(CHUNK, end - start)
                try:
                    mem.seek(start)
                    block = mem.read(size)
                except OSError:
                    continue
                for i in range(0, len(block), PAGE):
                    va, page, rva = start + i, block[i:i + PAGE], start + i - IMAGE_BASE
                    if 0 <= rva < len(program) and page == program[rva:rva + PAGE]:
                        source, offset = 3, rva
                    else:
                        source, offset = 0, at
                        if page != zero:
                            to.seek(at)
                            to.write(page)
                        at += PAGE
                    last = runs[-1] if runs else None
                    if last and last[3] == source and last[0] + last[1] == va and last[2] + last[1] == offset:
                        last[1] += PAGE
                    else:
                        runs.append([va, PAGE, offset, source])
        to.truncate(at)
    with open(os.path.join(out, "native_maps.txt"), "w") as f:
        f.writelines("%x %x %x %d\n" % tuple(r) for r in runs)
    return at


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("state")
    ap.add_argument("exe")
    ap.add_argument("--pid", type=int)
    ap.add_argument("--entry", type=lambda s: int(s, 16), default=FRAME, help=argparse.SUPPRESS)
    args = ap.parse_args()
    os.makedirs(args.state)  # never over another state
    pid = args.pid or find_pid()
    with tempfile.TemporaryDirectory() as d:
        laid = os.path.join(d, "PES2021.laid")
        lay_out(args.exe, laid)
        with Stopped(pid, args.entry) as stopped:
            r = general(stopped.tid)
            fp = registers(stopped.tid, NT_PRFPREG, 512)
            with open("/proc/%d/mem" % pid, "rb", 0) as mem:
                mem.seek(r["rsp"])
                back = struct.unpack("<Q", mem.read(8))[0]
            size = write_memory(pid, laid, args.state)
    with open(os.path.join(args.state, "native_ctx.bin"), "wb") as f:
        # The debugger's own flag (RF) is not PES's.
        f.write(struct.pack("<5Q", args.entry, back, r["gs_base"], r["eflags"] & ~0x10000, struct.unpack_from("<I", fp, 24)[0]))
        f.write(struct.pack("<16Q", *(r[name] for name in GPRS)) + fp[160:160 + 16 * 16])
    open(os.path.join(args.state, "start.txt"), "w").close()
    owner = os.stat(os.path.dirname(os.path.abspath(args.state)))
    for path in [args.state] + [os.path.join(args.state, n) for n in os.listdir(args.state)]:
        os.chown(path, owner.st_uid, owner.st_gid)
    print("take_state: %s, %.1f GB of memory" % (args.state, size / 1e9))


if __name__ == "__main__":
    main()
