#!/usr/bin/env python3
"""record.py STATE_DIR PES2021.exe OUT SECONDS: the start state as take_state.py takes it, and from the same frame on, at the start of every frame, the blocks
of blocks.txt and the frame's time, into OUT (zstd). Only reads. Ends after SECONDS, or when OUT.stop exists."""
import ctypes, numpy as np, os, threading, signal, struct, subprocess, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import take_state as T
H = os.environ['PES_REAL_WORK']

def slots(R, seconds=1.0):
    """What each slot of the match's table points to: PES fills it during a step and empties it at the end."""
    main, size = R.q(0x1436F3DC8), 0x2C00
    seen, end = {}, time.monotonic() + seconds
    while time.monotonic() < end:
        for i, v in enumerate(struct.unpack('<%dQ' % (size // 8), R.raw(main, size))):
            if 0x10000 < v < 0x140000000 and not v & 3: seen.setdefault(i * 8, set()).add(v)
    return main, seen

def blocks(R):
    """The match's table, and every stretch of memory its slots point into, as (begin, end)."""
    main, seen = slots(R); found = sorted({v for s in seen.values() for v in s}); spans = []
    for v in found:
        if spans and v - spans[-1][1] < 0x40000: spans[-1][1] = v
        else: spans.append([v, v])
    # what the last pointer of a stretch points to is a few pages long
    out = [(b & ~0xFFF, (e + 0x8000) & ~0xFFF) for b, e in spans if e > b]
    owner = R.q(0x1437F89E0) & ~0xFFF  # game_mode::MatchListener: the match's course
    # the fades of the three screens, whose time is the drawing's, and the cues by which scenes and drawing talk
    screens = R.q(0x1437F5CA8); fades = {f for i in range(3) for k in range(5) if (f := R.q(R.q(screens + 8 * i) + 0x18 + 8 * k))}
    out += [(f, f + 0x20) for f in fades if not any(b <= f < e for b, e in out)] + [(0x1436F4ED0, 0x1436F4FA8)]
    settings = R.q(0x143704E38) & ~7; out += [(settings + 0x98, settings + 0xA8)]  # how many pictures a second PES measures: replays and fades go by it
    found = sorted({(main & ~0xFFF, (main + 0x3FFF) & ~0xFFF), (owner, owner + 0x1000), *out}); whole = []
    for begin, end in found:  # without the pages nobody may read, which the kept states do not hold
        for b, e in R.readable():
            if max(b, begin) < min(e, end): whole.append((max(b, begin), min(e, end)))
    return whole, seen

class Reader:
    def __init__(self, pid): self.fd = os.open('/proc/%d/mem' % pid, os.O_RDONLY); self.maps = '/proc/%d/maps' % pid
    def readable(self):
        spans = []
        for line in open(self.maps):
            at, may = line.split()[:2]; b, e = (int(x, 16) for x in at.split('-'))
            if may[0] != 'r': continue
            if spans and spans[-1][1] == b: spans[-1][1] = e
            else: spans.append([b, e])
        return spans
    def raw(self, at, n):
        try: b = os.pread(self.fd, n, at)
        except OSError: b = b''
        return b + bytes(n - len(b))
    def q(self, at): return struct.unpack('<Q', self.raw(at, 8))[0]

class Later:
    """Further states of the same PES, as what changed since the first: PAGES (indices into the first's mem.bin and their new bytes), new pages, the ranges."""
    def __init__(self, state, image):
        self.dir, self.image = state, T.Image(image); self.image.__enter__()
        self.runs = [tuple(int(x, 16) if i < 3 else int(x) for i, x in enumerate(l.split())) for l in open(state + '/native_maps.txt')]
        self.base = np.memmap(state + '/mem.bin', np.uint64, 'r').reshape(-1, 512)
        self.begins = np.array([r[0] for r in self.runs], np.uint64)
        self.exe = np.memmap(image, np.uint8, 'r'); self.jobs = []
    def take(self, pid, step, context):
        out = self.dir + '/later_%06d' % step; runs, changed, pages, fresh = [], [], [], []
        def add(va, size, offset, source):
            l = runs[-1] if runs else None
            if l and l[3] == source and l[0] + l[1] == va and l[2] + l[1] == offset: l[1] += size
            else: runs.append([va, size, offset, source])
        end_of_base = self.base.shape[0]
        with open('/proc/%d/mem' % pid, 'rb', 0) as mem:
            old = iter(self.runs); run = next(old, None)
            for begin, end in T.ranges(pid):
                at = begin
                while at < end:
                    while run and run[0] + run[1] <= at: run = next(old, None)
                    known = run and run[0] <= at
                    stop = min(end, run[0] + run[1] if known else run[0] if run else end, at + T.CHUNK)
                    try: mem.seek(at); block = mem.read(stop - at)
                    except OSError: block = b''
                    n = len(block) // 4096
                    if n == 0: at = stop; continue
                    now = np.frombuffer(block, np.uint64, n * 512).reshape(-1, 512)
                    if known and run[3] == 0:
                        first = (run[2] + at - run[0]) // 4096; differ = np.flatnonzero((self.base[first:first + n] != now).any(1))
                        if len(differ): changed.append(differ + first); pages.append(now[differ].copy())
                        add(at, n * 4096, first * 4096, 0)
                    elif known:
                        first = run[2] + at - run[0]; same = (np.frombuffer(self.image.pread(n * 4096, first), np.uint64).reshape(-1, 512) == now).all(1)
                        if same.all(): add(at, n * 4096, first, 1)
                        else:
                            for i in range(n):
                                if same[i]: add(at + i * 4096, 4096, first + i * 4096, 1)
                                else: add(at + i * 4096, 4096, (end_of_base + sum(len(f) for f in fresh)) * 4096, 0); fresh.append(now[i:i + 1].copy())
                    else:
                        add(at, n * 4096, (end_of_base + sum(len(f) for f in fresh)) * 4096, 0); fresh.append(now.copy())
                    at += n * 4096
        none = np.zeros((0, 512), np.uint64)
        def write():
            z = subprocess.Popen(['zstd', '-q', '-3', '-T4', '-f', '-o', out + '.zst'], stdin=subprocess.PIPE)
            c = np.concatenate(changed or [np.zeros(0, np.int64)]).astype(np.int64); f = np.concatenate(fresh or [none])
            z.stdin.write(struct.pack('<QQ', len(c), len(f)) + c.tobytes()); [z.stdin.write(p.tobytes()) for p in pages]; z.stdin.write(f.tobytes()); z.stdin.close(); z.wait()
        open(out + '.maps', 'w').writelines('%x %x %x %d\n' % tuple(r) for r in runs); open(out + '.ctx', 'wb').write(context)
        job = threading.Thread(target=write); job.start(); self.jobs.append(job)
        return sum(map(len, changed)) + sum(map(len, fresh))

class Settle:
    """Before a step goes on: what PES loads from disk is there, and what it draws is drawn, as both are at once in our program. In how many steps a film is
    loaded or a fade is through is otherwise the PC's affair."""
    LOADED, READ, QUIET, HANDED_ON, LIMIT_s, DRAWN_s = 50_000_000, 16_000, 2, 12, 8.0, 0.15  # bytes by which a loading thread is known, or in one step; looks without a sign of it, and after a read
    WORKS_ns, SPINS = 5_000_000, 4000  # a second: a thread that works, and the runs of one that only asks for work over and over
    def __init__(self, pid):
        self.at = '/proc/%d/task/' % pid; before = {t: self.times(t) for t in os.listdir(self.at)}; time.sleep(1); after = {t: self.times(t) for t in before}
        self.loads = {t: n for t in before if (n := self.bytes(t)) > self.LOADED}
        self.draws = {t for t in before if after[t][0] - before[t][0] > self.WORKS_ns and after[t][1] - before[t][1] < self.SPINS}
        self.reads = self.late = self.calls = 0; self.late_at = []; self.spent = 0.0
    def held(self, tid):  # the game stands still: who goes on all the same has nothing to do with it
        self.loads.pop(str(tid), 0); self.draws.discard(str(tid)); time.sleep(0.5); seen = dict.fromkeys(self.draws, 0)
        for _ in range(200):
            for t in seen: seen[t] += not self.asleep(t)
            time.sleep(0.002)
        self.draws = {t for t, n in seen.items() if n < 10}
    def text(self, t, what):
        try: return open(self.at + t + what, 'rb').read()
        except OSError: return b''
    def times(self, t): x = self.text(t, '/schedstat').split() or (0, 0, 0); return int(x[0]), int(x[2])
    def bytes(self, t): return int((self.text(t, '/io').split() or (0, 0))[1])
    def asleep(self, t): return self.text(t, '/stat').rsplit(b')', 1)[-1][1:2] not in (b'R', b'D')
    def __call__(self):
        self.calls += 1; t, quiet, need, began = time.monotonic(), 0, self.QUIET, dict(self.loads)
        while quiet < need:
            still = all(map(self.asleep, self.draws))
            for thread, before in self.loads.items():
                now = self.bytes(thread); still &= now - before < 4096 and self.asleep(thread); self.loads[thread] = now
                if now - began[thread] > self.READ: need = self.HANDED_ON
            quiet = quiet + 1 if still else 0
            if time.monotonic() - t > (self.LIMIT_s if need > self.QUIET else self.DRAWN_s): self.late += 1; self.late_at.append(self.calls); break
            time.sleep(0.0003)
        self.reads += need > self.QUIET; self.spent += time.monotonic() - t

CLOCK = 0x141B34A5D  # in PES's clock (0x141B34A30), what it will answer is in rax

def main():
    state, image, out, seconds = sys.argv[1], sys.argv[2], sys.argv[3], float(sys.argv[4])
    os.makedirs(state)
    pid = T.find_pid(); R = Reader(pid); B, seen = blocks(R)
    with open(out + '.slots', 'w') as f: f.writelines('%x %x\n' % (o, v) for o in sorted(seen) for v in sorted(seen[o]))
    file = open(out, 'wb'); z = subprocess.Popen(['zstd', '-q', '-3', '-T3', '-c'], stdin=subprocess.PIPE, stdout=file)
    total = sum(e - b for b, e in B); head = '\n'.join('%x %x' % b for b in B).encode(); last = np.zeros(total // 8, np.uint64); print('%d stretches, %.2f MB a frame' % (len(B), total / 1e6), flush=True)
    z.stdin.write(struct.pack('<4sI', b'PREC', len(head)) + head)
    settle = Settle(pid)
    with T.Stopped(pid, T.FRAME) as S:
        r = T.general(S.tid); fp = T.registers(S.tid, T.NT_PRFPREG, 512)
        size = T.write_memory(pid, image, state)
        def context(r, fp): return struct.pack('<5Q', T.FRAME, R.q(r['rsp']), r['gs_base'], r['eflags'] & ~0x10000, struct.unpack_from('<I', fp, 24)[0]) + struct.pack('<16Q', *(r[n] for n in T.GPRS)) + fp[160:160 + 256]
        with open(state + '/native_ctx.bin', 'wb') as f: f.write(context(r, fp))
        later, again, was, every = Later(state, image), 0, 0x10, 1500
        open(state + '/start.txt', 'w').close()
        print('state %.1f GB' % (size / 1e9), flush=True)
        for tid in list(S.held):  # only the game's own thread keeps the breakpoint
            if tid != S.tid: S.breakpoint(tid, False); S.go(tid, 0)
        for tid, sig, _ in S.passed_on: os.kill(tid, sig) if sig not in (signal.SIGTRAP, signal.SIGSTOP) else None
        S.passed_on = []
        T.ptrace(T.POKEUSER, S.tid, T.DEBUG_REGISTERS + 8, CLOCK); T.ptrace(T.POKEUSER, S.tid, T.DEBUG_REGISTERS + 7 * 8, 0b101)  # the first two breakpoints
        clock = open(out + '.clock', 'wb'); player = open(out + '.replay', 'wb')  # the player of replays, where there is one: made and unmade on the way
        settle.held(S.tid); print('%d threads load, %d draw' % (len(settle.loads), len(settle.draws)), flush=True)
        end, n, worst, spent, began = time.monotonic() + seconds, 0, 0, 0, time.monotonic()
        while True:
            settle(); t = time.monotonic(); r = T.general(S.tid)
            now = np.frombuffer(b''.join(R.raw(b, e - b) for b, e in B), np.uint64)
            z.stdin.write(struct.pack('<IQQQd', n, r['rcx'], r['rdx'], time.clock_gettime_ns(time.CLOCK_MONOTONIC), time.time()) + R.raw(r['rdx'], 0x40)); z.stdin.write((now ^ last).tobytes()); last = now; n += 1
            now_state = R.raw(R.q(0x1437F89E0) + 0x28, 1)[0]; plays = R.q(R.q(0x1437F89E0) + 0x138)
            if plays: player.write(struct.pack('<IQ', n - 1, plays) + R.raw(plays, 0x680))
            if now_state == 0x10 and was != 0x10: again = n + 30  # half a second after PES is back from a scene, a replay or a break
            if now_state == 0x10 and n > 1 and (n == again or n - again >= every):
                again = n; t1 = time.monotonic(); k = later.take(pid, n, context(r, T.registers(S.tid, T.NT_PRFPREG, 512))); print('later %d: %d pages, %.1f s' % (n, k, time.monotonic() - t1), flush=True)
            was = now_state
            d = time.monotonic() - t; worst = max(worst, d); spent += d
            if t > end or os.path.exists(out + '.stop') or R.raw(R.q(0x1437F89E0) + 0x28, 1)[0] in (0, 0x15): break
            S.go(S.tid)
            while True:
                stop = S.wait(-1, time.monotonic() + 20)
                if stop is None: raise SystemExit('no frame in 20 s')
                tid, sig, event = stop
                if tid == S.tid and sig == signal.SIGTRAP and not event:
                    now_at = T.general(tid)
                    if now_at['rip'] == T.FRAME: break
                    if now_at['rip'] == CLOCK: clock.write(struct.pack('<IQ', n - 1, now_at['rax']))  # the step under way
                S.go(tid, 0 if event or sig == signal.SIGTRAP else sig)
    clock.close(); player.close(); z.stdin.close(); z.wait(); [j.join() for j in later.jobs]
    print('%d frames in %.0f s, %.2f ms each, worst %.1f ms, %.1f MB' % (n, time.monotonic() - began, 1e3 * spent / n, 1e3 * worst, os.path.getsize(out) / 1e6))
    print('loading in %d steps, waited %.0f s, %d not in time' % (settle.reads, settle.spent, settle.late)); print('not in time before steps', *(n - 1 for n in settle.late_at))
    u = os.stat(H)
    for d in (state,):
        for p in [d] + [d + '/' + x for x in os.listdir(d)]: os.chown(p, u.st_uid, u.st_gid)
    os.chown(out, u.st_uid, u.st_gid)
main()
