#!/usr/bin/env python3
"""measure.py: tools/dev/soak.py, and with each result what PES itself counted in the match.

    measure.py ...                       soak.py's own arguments
    measure.py --compare A B [NAME...]   A, B: results.jsonl of the same runs from two PES folders; per count the means, the spread and the difference by pairs

"counts": for each side the sum over its men of PES's 177 counters a man, by number, then its 63 counters a team.
"actions": for each side how often one of its men began each action, by PES's number of the action.
PES keeps the counters in *(*(G + 0x29B0) + 0xE0) + 0x750D0: a man's record is 0x2134 long, a counter has nine cells, one for each part of the match.
"""
import json, os, statistics, struct, sys
G, TEAM, MEN, MAN, SHOOT_OUT_CELL = 0x1436F3DC8, 0x59650, 0x64D8, 0x2134, 5
MAN_COUNTS, TEAM_COUNTS = 177, 63
NAMES = {   # 1404DCA70 and 142100510, which print them, and 140A22130, which adds them up
    'goals': lambda s: s['score'], 'shots': 0x06, 'shots on target': 0x11, 'passes': 0x16, 'passes that arrived': 0x17, 'tackles': 0x31, 'tackles won': 0x32,
    'interceptions': 0x36, 'dribbles': 0x41, 'dribbles past a man': 0x42, 'fouls': 0x4D,
    'offsides': lambda s: [sum(f['kind'] == 1 for f in s['fouls']), 0], 'sliding': (0xB, 0xC), 'standing tackle': (0xD,), 'block': (0xE,), 'stagger': (0x10,), 'fall': (0x11,)}
def value(run, name):
    k = NAMES[name]
    if callable(k): return sum(k(run))
    if isinstance(k, tuple): return sum(side.get(str(a), 0) for side in run['actions'] for a in k)
    return sum(side[k] for side in run['counts'])
def compare(a, b, *names):
    a, b = ({(r['of_seed'], r['run']): r for r in map(json.loads, open(p)) if not r['ended'].startswith(('cut', 'the runner')) and 'counts' in r} for p in (a, b))
    both = sorted(set(a) & set(b)); n = len(both); print('%d matches from both folders' % n)
    print('%-20s %9s %7s   %9s %7s   %9s %8s' % ('', 'A: mean', 'spread', 'B: mean', 'spread', 'B - A', '+- (95%)'))
    for name in names or NAMES:
        x, y = [value(a[k], name) for k in both], [value(b[k], name) for k in both]; d = [q - p for p, q in zip(x, y)]
        t = {11: 2.20, 23: 2.07}.get(n - 1, 2.26 if n < 12 else 2.1); e = t * statistics.stdev(d) / n ** .5
        print('%-20s %9.2f %7.2f   %9.2f %7.2f   %+9.2f %8.2f  %s' % (name, statistics.mean(x), statistics.stdev(x), statistics.mean(y), statistics.stdev(y), statistics.mean(d), e,
              'differs' if abs(statistics.mean(d)) > e else 'within the spread'))
if sys.argv[1:2] == ['--compare']: compare(*sys.argv[2:]); sys.exit()
sys.path.insert(0, os.environ.get('SOAK_DIR') or os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); import soak
class Counting(soak.Watch):
    counts, before = None, None
    def take(self, frame):
        super().take(frame)
        if not hasattr(self, 'actions'): self.actions = [{}, {}]
        try:
            g = self.memory(G, 'Q')
            men = [self.memory(g + 0x19C8 + 0x28 * i, 'Q') for i in range(22)]; now = [self.memory(m + 1, 'B') if m else 0 for m in men]   # 140A48910; the second byte is the action
            for i in range(22):
                if self.before and now[i] != self.before[i]: side = self.actions[i // 11]; side[now[i]] = side.get(now[i], 0) + 1
            self.before = now
            if self.frames % 200 == 0: self.read_counts(g)
        except (OSError, struct.error): pass   # the match is being made or taken down
    def read_counts(self, g):
        e = self.memory(self.memory(g + 0x29B0, 'Q') + 0xE0, 'Q') + 0x750D0; new = []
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
    def result(self): return {**super().result(), 'counts': self.counts, 'actions': getattr(self, 'actions', None)}
soak.Watch = Counting; soak.main()
