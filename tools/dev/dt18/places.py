#!/usr/bin/env python3
"""places.py MAP ROOT: the places in the file that fieldmap.py cannot find, because the record there jumps to another part of itself.

Read by hand in the record loaders: rating 141E750B0, teamEmotion 141E6AD80, feintCommand 141E727E0, and the loader slot of each other class.
Object -> [(first place in memory, how many, step in memory, where the jump stands or None, first place after it, step)]
"""
import json, os, struct, subprocess, sys
import other_root as o
RUNS = {'animeAgingFreeMove': [(20, 1, 0, None, 12, 0)],
 'animeAgingKick': [(16, 1, 0, None, 8, 0)],
 'ballplayer': [(75040, 1, 0, 8, 140, 0)],
 'feintCommand': [(2312, 2, 4, None, 20, 4)],
 'pes15Test': [(8, 2, 4, None, 0, 4), (48, 1, 0, None, 12, 0)],
 'rating': [(8, 11, 4, 0, 0, 4), (52, 4, 4, None, 4, 4), (68, 10, 4, 20, 0, 4), (108, 10, 4, 24, 0, 4), (148, 10, 4, 28, 0, 4),
            (188, 10, 4, 32, 0, 4), (228, 10, 4, 36, 0, 4), (268, 10, 4, 40, 0, 4), (308, 10, 4, 44, 0, 4), (348, 10, 4, 48, 0, 4),
            (388, 10, 4, 52, 0, 4), (428, 10, 4, 56, 0, 4), (504, 2, 4, None, 64, 4), (608, 12, 4, None, 84, 4)],
 'teamEmotion': [(40, 21, 40, 0, 4, 8), (848, 1, 0, None, 4, 0), (852, 6, 4, 8, 0, 4)],
 'throughpass': [(272, 1, 0, None, 192, 0)]}
def main(path, root):
    m = json.load(open(path)); n = 0
    for name, runs in RUNS.items():
        flat = o.unpack(subprocess.run([os.environ['PES_READER'], '--pes21-root', root, 'cat', o.FOLDER + m[name]['file']], capture_output=True, check=True).stdout)
        at = o.table(flat)[name][0]; to = {}
        for mem, count, step, jump, first, width in runs:
            start = first + (struct.unpack_from('<I', flat, at + jump)[0] if jump is not None else 0)
            to.update({mem + k * step: start + k * width for k in range(count)})
        have = m[name].setdefault('smap', {})
        for f in m[name]['fields']:
            if str(f[2]) not in have and f[2] in to: have[str(f[2])] = to[f[2]]; n += 1
    json.dump(m, open(path, 'w')); print(n, 'places added')
if __name__ == '__main__': main(*sys.argv[1:])
