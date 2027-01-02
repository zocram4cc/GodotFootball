import struct, subprocess, numpy as np
H = 4 + 8 * 4 + 8 + 0x0
class Rec:
    """A recording of record.py: ranges, then frame after frame as (n, rcx, rdx, mono_ns, time, head bytes, memory)."""
    def __init__(s, path):
        s.p = subprocess.Popen(['zstd', '-dc', path], stdout=subprocess.PIPE, bufsize=1 << 24); f = s.p.stdout
        n = struct.unpack('<4sI', f.read(8))[1]; s.ranges = [tuple(int(x, 16) for x in l.split()) for l in f.read(n).decode().splitlines()]
        s.total = sum(e - b for b, e in s.ranges); s.mem = np.zeros(s.total // 8, np.uint64)
    def __iter__(s):
        while True:
            h = s.p.stdout.read(36)
            if len(h) < 36: return
            h = struct.unpack('<IQQQd', h); t = s.p.stdout.read(0x40); d = s.p.stdout.read(s.total)
            if len(d) < s.total: return
            s.mem = s.mem ^ np.frombuffer(d, np.uint64); yield h, t, s.mem
    def at(s, mem, va, n):
        o = 0
        for b, e in s.ranges:
            if b <= va < e: return mem.view(np.uint8)[o + va - b:o + va - b + n].tobytes()
            o += e - b
