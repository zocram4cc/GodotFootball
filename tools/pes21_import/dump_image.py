#!/usr/bin/env python3
"""Read-only dump of the running PES 2021 executable image.

Usage: sudo -n python3 dump_image.py OUT.bin [--force] [--pid PID]
       On Windows, without sudo: python dump_image.py OUT.bin

Finds the PES2021.exe process, reads its whole image range through
/proc/<pid>/mem (opened O_RDONLY; on Windows with ReadProcessMemory;
never writes, never pauses the game),
and writes a flat dump: file offset = VA - 0x140000000. Also writes
OUT.bin.maps (the mappings used, the PE section table, unreadable ranges).

The end address is derived from the PE section table read from the
process's own memory (max section end, page-rounded), not a constant, so
the script keeps working if the image layout changes. Unreadable pages
are zero-filled and listed in the .maps file.

Refuses to overwrite an existing OUT.bin without --force.
"""
import argparse
import csv
import os
import struct
import subprocess
import sys

BASE = 0x140000000
PAGE = 0x1000
CHUNK = 1 << 22  # 4 MiB per read: the dump streams, never held whole


class WindowsProcess:
    """The process's memory as read_mem reads a file, and its mappings as /proc/PID/maps lists them. Windows only."""
    QUERY_AND_READ = 0x0410
    COMMITTED, GUARD, NO_ACCESS = 0x1000, 0x100, 0x01

    def __init__(self, pid):
        import ctypes
        from ctypes import wintypes
        self.ctypes, self.kernel = ctypes, ctypes.WinDLL("kernel32", use_last_error=True)
        self.kernel.OpenProcess.restype = wintypes.HANDLE
        self.kernel.ReadProcessMemory.argtypes = [wintypes.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)]
        self.kernel.VirtualQueryEx.argtypes = [wintypes.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t]
        self.kernel.VirtualQueryEx.restype = ctypes.c_size_t
        self.handle = wintypes.HANDLE(self.kernel.OpenProcess(self.QUERY_AND_READ, False, pid))
        if not self.handle:
            raise SystemExit("dump_image: Windows refuses to read process %d (error %d); run this as administrator"
                             % (pid, ctypes.get_last_error()))
        self.at = 0

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.kernel.CloseHandle(self.handle)

    def seek(self, va):
        self.at = va

    def read(self, n):
        buffer, got = self.ctypes.create_string_buffer(n), self.ctypes.c_size_t()
        if not self.kernel.ReadProcessMemory(self.handle, self.at, buffer, n, self.ctypes.byref(got)):
            raise OSError("no memory at %#x" % self.at)
        return buffer.raw[:got.value]

    def maps(self, end):
        """(from, to, protection) of the readable ranges from BASE to end."""
        va, about = BASE, self.ctypes.create_string_buffer(48)  # MEMORY_BASIC_INFORMATION
        while va < end and self.kernel.VirtualQueryEx(self.handle, va, about, len(about)):
            start, _, _, _, _, size, state, protect, _, _ = struct.unpack("<QQIHHQIIII", about.raw)
            if state == self.COMMITTED and not protect & (self.GUARD | self.NO_ACCESS):
                yield start, start + size, "%#x" % protect
            va = start + size


def linux_maps(pid):
    for line in open("/proc/%d/maps" % pid):
        rng, perm = line.split()[:2]
        lo, hi = (int(x, 16) for x in rng.split("-"))
        if hi > BASE:
            yield lo, hi, perm


def find_pid():
    if os.name == "nt":
        listed = subprocess.check_output(["tasklist", "/fo", "csv", "/nh"], text=True)
        for name, pid, *_ in csv.reader(listed.splitlines()):
            if name.lower() == "pes2021.exe":
                return int(pid)
        raise SystemExit("dump_image: PES2021.exe does not run (start PES 2021 and reach the main menu first)")
    out = subprocess.check_output(["pgrep", "-x", "PES2021.exe"]).split()
    if not out:
        raise SystemExit("dump_image: no PES2021.exe process found "
                         "(start PES 2021 and reach the main menu first)")
    return int(out[0])


def read_mem(mem, va, n):
    """Read n bytes at VA; short/failed reads return None."""
    try:
        mem.seek(va)
        b = mem.read(n)
    except OSError:
        return None
    return b if len(b) == n else None


def image_end(mem):
    """End of the image from the PE section table in process memory.

    Returns (end_va, sections) with sections a list of (name, va, vsz).
    Falls back to the optional header's SizeOfImage if the section table
    is unreadable.
    """
    dos = read_mem(mem, BASE, 0x40)
    if dos is None or dos[:2] != b"MZ":
        raise SystemExit("dump_image: no MZ header at %#x" % BASE)
    (e_lfanew,) = struct.unpack_from("<I", dos, 0x3C)
    coff = read_mem(mem, BASE + e_lfanew, 24)
    if coff is None or coff[:4] != b"PE\0\0":
        raise SystemExit("dump_image: no PE signature at %#x" % (BASE + e_lfanew))
    count = struct.unpack_from("<H", coff, 6)[0]
    optsz = struct.unpack_from("<H", coff, 20)[0]
    # SizeOfImage sits at optional-header+56 (PE32+); read-only fallback when the
    # section table itself is unreadable.
    oh = read_mem(mem, BASE + e_lfanew + 24, 60)
    size_of_image = struct.unpack_from("<I", oh, 56)[0] if oh and len(oh) == 60 else 0
    raw = read_mem(mem, BASE + e_lfanew + 24 + optsz, 40 * count)
    sections = []
    if raw is not None:
        for i in range(count):
            name, vsz, rva = struct.unpack_from("<8sII", raw, 40 * i)
            name = name.split(b"\0")[0].decode("ascii", "replace")
            if vsz == 0 and struct.unpack_from("<I", raw, 40 * i + 16)[0] == 0:
                break  # trailing garbage entries past the real table
            if vsz:
                sections.append((name, BASE + rva, vsz))
    if sections:
        end = max(va + vsz for _, va, vsz in sections)
        return (end + PAGE - 1) & ~(PAGE - 1), sections
    if size_of_image:
        return BASE + size_of_image, []
    raise SystemExit("dump_image: could not read the PE section table")


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("out", help="dump file to write")
    ap.add_argument("--force", action="store_true",
                    help="overwrite an existing dump file")
    ap.add_argument("--pid", type=int, default=None,
                    help="PES2021.exe pid (default: first pgrep match)")
    args = ap.parse_args()

    if os.path.exists(args.out) and not args.force:
        raise SystemExit("dump_image: %s exists (use --force to overwrite)"
                         % args.out)
    if os.path.exists(args.out + ".maps") and not args.force:
        raise SystemExit("dump_image: %s exists (use --force to overwrite)"
                         % (args.out + ".maps"))

    pid = args.pid or find_pid()
    with WindowsProcess(pid) if os.name == "nt" else open("/proc/%d/mem" % pid, "rb", buffering=0) as mem:
        end, sections = image_end(mem)
        maps = list(mem.maps(end) if os.name == "nt" else linux_maps(pid))
        kept = [(max(lo, BASE), min(hi, end), perm)
                for lo, hi, perm in maps if lo < end]
        bad = []
        with open(args.out, "wb") as f:
            f.truncate(end - BASE)
            for lo, hi, perm in kept:
                a = lo
                while a < hi:
                    n = min(CHUNK, hi - a)
                    b = read_mem(mem, a, n)
                    if b is None:
                        bad.append((a, n))
                        b = b"\0" * n
                    f.seek(a - BASE)
                    f.write(b)
                    a += n

    with open(args.out + ".maps", "w") as m:
        m.write("pid %d\n" % pid)
        m.write("base %#x end %#x (from PE section table)\n" % (BASE, end))
        for name, va, vsz in sections:
            m.write("section %s %#x vsz %#x\n" % (name, va, vsz))
        for lo, hi, perm in kept:
            m.write("%#x-%#x %s\n" % (lo, hi, perm))
        for a, n in bad:
            m.write("UNREADABLE %#x+%#x\n" % (a, n))
    print("pid %d: %#x..%#x, %d maps, %d unreadable chunks -> %s"
          % (pid, BASE, end, len(kept), len(bad), args.out))


if __name__ == "__main__":
    main()
