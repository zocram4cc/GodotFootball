#!/usr/bin/env python3
"""measure.py: tools/dev/soak.py, and with each result what PES itself counted in the match.

    measure.py ...                       soak.py's own arguments
    measure.py --compare A B [NAME...]   A, B: results.jsonl of the same runs from two PES folders; per count the means, the spread and the difference by pairs

"counts": for each side the sum over its men of PES's 177 counters a man, by number, then its 63 counters a team.
The counters lie at S + 0x750D0: a man's record is 0x2134 long, a counter has nine cells, one for each part of the match. S is at +0xBD08 of the
object with the class table 0x142640180, which is searched in the program's memory; S + 0x1900 must hold 8.
"""
import json, os, statistics, struct, sys
STATS_CLASS, TEAM, MEN, MAN, SHOOT_OUT_CELL = 0x142640180, 0x59650, 0x64D8, 0x2134, 5
MAN_COUNTS, TEAM_COUNTS = 177, 63
NAMES = {   # 1404DCA70 and 142100510, which print them, and 140A22130, which adds them up
    'goals': lambda s: s['score'], 'shots': 0x06, 'shots on target': 0x11, 'passes': 0x16, 'passes that arrived': 0x17, 'tackles': 0x31, 'tackles won': 0x32,
    'interceptions': 0x36, 'dribbles': 0x41, 'dribbles past a man': 0x42, 'fouls given': lambda s: [sum(f['kind'] in (2, 3) for f in s['fouls']), 0],
    'offsides': lambda s: [sum(f['kind'] == 1 for f in s['fouls']), 0]}
def value(run, name):
    k = NAMES[name]
    if callable(k): return sum(k(run))
    return sum(side[k] for side in run['counts'])
def compare(a, b, *names):
    a, b = ({(r['of_seed'], r['run']): r for r in map(json.loads, open(p)) if r['ended'] == 'whistle and leave' and r.get('counts')} for p in (a, b))
    both = sorted(set(a) & set(b)); n = len(both); print('%d matches from both folders' % n)
    if n < 12: sys.exit('fewer than 12: no verdict')
    print('%-20s %9s %7s   %9s %7s   %9s %8s' % ('', 'A: mean', 'spread', 'B: mean', 'spread', 'B - A', '+- (95%)'))
    for name in names or NAMES:
        x, y = [value(a[k], name) for k in both], [value(b[k], name) for k in both]; d = [q - p for p, q in zip(x, y)]
        t = 2.20 if n < 24 else 2.07; e = t * statistics.stdev(d) / n ** .5
        print('%-20s %9.2f %7.2f   %9.2f %7.2f   %+9.2f %8.2f  %s' % (name, statistics.mean(x), statistics.stdev(x), statistics.mean(y), statistics.stdev(y), statistics.mean(d), e,
              'differs' if abs(statistics.mean(d)) > e else 'within the spread'))
if sys.argv[1:2] == ['--compare']: compare(*sys.argv[2:]); sys.exit()
sys.path.insert(0, os.environ.get('SOAK_DIR') or os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); import soak
class Counting(soak.Watch):
    counts, stats = None, None
    def take(self, frame):
        super().take(frame)
        if self.frames % 200: return
        try:
            if self.stats is None: self.stats = self.find()
            if self.stats: self.read_counts(self.memory(self.stats + 0xBD08, 'Q'))
        except (OSError, struct.error): pass   # the match is being made or taken down
    def find(self):
        fd = self.memory.file.fileno(); want = struct.pack('<Q', STATS_CLASS)
        for l in open('/proc/%d/maps' % self.memory.pid):
            a, b = (int(x, 16) for x in l.split()[0].split('-'))
            if l.split()[1][:2] != 'rw' or b - a > 4 << 30: continue
            for at in range(a, b, 16 << 20):
                try: raw = os.pread(fd, min(16 << 20, b - at), at)
                except OSError: break
                i = raw.find(want)
                while i >= 0:
                    if not i % 8:
                        try:
                            if self.memory(self.memory(at + i + 0xBD08, 'Q') + 0x1900, 'i') == 8: return at + i
                        except (OSError, struct.error): pass
                    i = raw.find(want, i + 1)
    def read_counts(self, s):
        e = s + 0x750D0; new = []
        for t in (0, 1):
            team = e + t * TEAM; total = [0] * MAN_COUNTS
            for k in range(40):
                man = team + MEN + k * MAN
                if self.memory(man + 0x18EC, 'b') == -1: continue
                raw = os.pread(self.memory.file.fileno(), MAN_COUNTS * 36, man + 8)
                for i in range(MAN_COUNTS): total[i] += sum(struct.unpack_from('<%dI' % SHOOT_OUT_CELL, raw, i * 36))
            raw = os.pread(self.memory.file.fileno(), TEAM_COUNTS * 36, team + 0x20C)
            new.append(total + [sum(struct.unpack_from('<%dI' % SHOOT_OUT_CELL, raw, i * 36)) for i in range(TEAM_COUNTS)])
        if self.counts is None or new[0][0x16] + new[1][0x16] >= self.counts[0][0x16] + self.counts[1][0x16]: self.counts = new
    def result(self): return {**super().result(), 'counts': self.counts}
soak.Watch = Counting; soak.main()
