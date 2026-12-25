#!/usr/bin/env python3
"""same_match.py: tools/dev/soak.py with checksums of every frame, to tell whether two runs were the same match, and where not.

    same_match.py ... soak.py's own arguments      also writes OUT/SEED-NUMBER.sums, one line a frame, one checksum a part
    same_match.py --compare A.sums B.sums          per part of the frame: how many frames differ, the first and the last

The match is `ball` and `men`; `debug` is left out of the verdict: it holds times and the files PES still waits for, which depend on the disk.
KEEP_FRAMES=100-120 also writes these frames whole to OUT/frames.bin. LAST_FRAME=1200 ends the match there.
"""
import os, sys, zlib
PARTS = ('ball', 'men', 'hud', 'people', 'camera', 'hands', 'popups', 'coach', 'objects', 'debug', 'stadium', 'ball_rotation', 'nets', 'cuts', 'cues')
if sys.argv[1:2] == ['--compare']:
    a, b = ([l.split() for l in open(p)] for p in sys.argv[2:4]); same = len(a) == len(b); print(len(a), 'and', len(b), 'frames')
    for i, part in enumerate(PARTS):
        off = [n for n, (x, y) in enumerate(zip(a, b)) if x[i] != y[i]]
        if off: print('%-14s %6d frames differ, %d to %d' % (part, len(off), off[0], off[-1]))
        if off and part != 'debug': same = False
    print('the same match' if same else 'NOT the same'); sys.exit(not same)
sys.path.insert(0, os.environ.get('SOAK_DIR') or os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); import soak
NAMES = ['men[0].present' if p == 'men' else p for p in PARTS]   # soak.py's layout has another "men"
soak.FIELDS.update({p: '0s' for p in NAMES if p not in soak.FIELDS})   # so that layout() finds their places
keep = [int(x) for x in os.environ.get('KEEP_FRAMES', '1-0').split('-')]
last = int(os.environ.get('LAST_FRAME', 0))
class Sums(soak.Watch):
    def take(self, frame):
        if not hasattr(self, 'sums'):
            self.sums = open(Sums.path, 'w'); self.n = 0; at = [self.at[p] for p in NAMES]; assert at == sorted(at); self.cut = list(zip(at, at[1:] + [len(frame)]))
        view = memoryview(frame); self.sums.write(' '.join('%08x' % zlib.crc32(view[i:j]) for i, j in self.cut) + '\n')
        if keep[0] <= self.n <= keep[1]: open(os.path.join(os.path.dirname(Sums.path), 'frames.bin'), 'ab').write(view)
        self.n += 1
        if self.n == last: self.sums.close(); os._exit(0)   # the program ends by itself: nobody reads its pipe any more
        return super().take(frame)
plan = soak.Soak.plan
def named(self, number):
    p = plan(self, number); Sums.path = os.path.join(self.args.out, '%d-%05d.sums' % (self.args.seed, number)); return p
soak.Soak.plan = named; soak.Watch = Sums; soak.main()
