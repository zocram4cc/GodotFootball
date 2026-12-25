#!/usr/bin/env python3
"""same_match.py: tools/dev/soak.py with a checksum of every frame (without debug.frame_ms, how long it took to make), to tell whether two runs were the same match.

    same_match.py ... soak.py's own arguments      also writes OUT/SEED-NUMBER.sums, one checksum a frame
    same_match.py --compare A.sums B.sums          the first frame that differs
"""
import os, sys, zlib
if sys.argv[1:2] == ['--compare']:
    a, b = (open(p).read().split() for p in sys.argv[2:4]); n = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), None)
    print('%d and %d frames, %s' % (len(a), len(b), 'first difference at frame %d' % n if n is not None else 'equal' if len(a) == len(b) else 'equal as far as the shorter one goes')); sys.exit()
sys.path.insert(0, os.environ.get('SOAK_DIR') or os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); import soak
soak.FIELDS['debug.frame_ms'] = 'f'   # so that layout() finds its place
class Sums(soak.Watch):
    def take(self, frame):
        if not hasattr(self, 'sums'): self.sums = open(Sums.path, 'w')
        at = self.at['debug.frame_ms']; self.sums.write('%08x\n' % zlib.crc32(memoryview(frame)[at + 4:], zlib.crc32(memoryview(frame)[:at]))); return super().take(frame)
plan = soak.Soak.plan
def named(self, number):
    p = plan(self, number); Sums.path = os.path.join(self.args.out, '%d-%05d.sums' % (self.args.seed, number)); return p
soak.Soak.plan = named; soak.Watch = Sums; soak.main()
