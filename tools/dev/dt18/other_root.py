#!/usr/bin/env python3
"""other_root.py: a PES folder that differs from yours in chosen dt18 fields only, for pes_match to play from.

    other_root.py READS ROOT NEW_ROOT WHAT...      READS: reads.json of the reader search (field -> place in the file)

WHAT is OBJECT (all its fields), OBJECT:PATTERN (fields whose name fits, * for any text), each with =VALUE for a value of your
own; - instead of all of them reads them from stdin. Without a value a float becomes 77, a whole number 3 and a bool the other way round. NEW_ROOT is made of links; only the
archives that hold the tables are copied and changed inside, at the same length. The tables lie in constant_match, _player,
_team, _positionCK, _positionPK; the copy that counts is the last one that a download archive lays over dt18.
"""
import fnmatch, glob, json, os, shutil, struct, subprocess, sys, zlib
FOLDER = 'common/match/constant/'
def unpack(raw): return zlib.decompress(raw[16:]) if raw[3:8] == b'WESYS' else raw
def pack(flat, like):
    if like[3:8] != b'WESYS': return flat
    def press(*how): c = zlib.compressobj(*how); return c.compress(flat) + c.flush()
    room, z = len(like) - 16, None
    for how in ((level, zlib.DEFLATED, 15, mem, way) for mem in (8, 9, 7, 6, 5, 4, 3, 2, 1) for way in (0, 1) for level in (9, 8, 7, 6)):
        c = press(*how); z = c if z is None or len(c) < len(z) else z
        if len(z) <= room: break
    else: raise SystemExit('the changed table does not fit: %d > %d bytes' % (len(z), room))
    return like[:8] + struct.pack('<II', len(z), len(flat)) + z.ljust(len(like) - 16, b'\0')
def table(flat):
    n, t = struct.unpack_from('<II', flat); out = {}
    for i in range(n):
        off, size, name = struct.unpack_from('<III', flat, t + 12 * i); out[flat[name:flat.index(b'\0', name)].decode()[:-2]] = (off, size)
    return out
def main(reads, root, new, *what):
    reads = json.load(open(reads)); reader = os.environ['PES_READER']; os.makedirs(new)
    for e in os.listdir(root):
        if e not in ('Data', 'download'): os.symlink(os.path.join(root, e), os.path.join(new, e))
    for d in ('Data', 'download'):
        os.mkdir(os.path.join(new, d))
        for e in os.listdir(os.path.join(root, d)): os.symlink(os.path.join(root, d, e), os.path.join(new, d, e))
    wish = []
    if what[:1] == ('-',): what = sys.stdin.read().split()
    for w in what:
        w, _, v = w.partition('='); o, _, p = w.partition(':'); wish.append((o, p or '*', v))
    changed = 0
    for f in ('match', 'player', 'team', 'positionCK', 'positionPK'):
        raw = subprocess.run([reader, '--pes21-root', root, 'cat', FOLDER + 'constant_%s.bin' % f], capture_output=True, check=True).stdout
        flat = bytearray(unpack(raw)); at = table(flat); n = 0
        for o, p, v in wish:
            if o not in at: continue
            for x in reads[o]:
                if x['blob'] is None or not fnmatch.fnmatchcase(x['name'], p.replace('[', '[[]')): continue
                a = at[o][0] + x['blob']
                if x['type'] == 'bool': flat[a] = int(v) if v else not flat[a]
                elif x['type'] == 'f32': struct.pack_into('<f', flat, a, float(v or 77))
                else: struct.pack_into('<i', flat, a, int(v or 3))
                n += 1
        if not n: continue
        done = pack(bytes(flat), raw); places = 0
        for c in glob.glob(new + '/Data/dt18_all.cpk') + glob.glob(new + '/download/*.cpk'):
            if os.path.getsize(c) > 64 << 20: continue
            b = open(c, 'rb').read(); i = b.find(raw)
            if i < 0: continue
            real = c + '.new'; open(real, 'wb').write(b[:i] + done + b[i + len(raw):]); os.unlink(c); os.rename(real, c); places += 1
        if not places: raise SystemExit('constant_%s.bin was not found in an archive' % f)
        back = unpack(subprocess.run([reader, '--pes21-root', new, 'cat', FOLDER + 'constant_%s.bin' % f], capture_output=True, check=True).stdout)
        if back != bytes(flat): raise SystemExit('constant_%s.bin does not read back' % f)
        changed += n; print('constant_%s.bin: %d values changed' % (f, n))
    if not changed: raise SystemExit('nothing fits')
if __name__ == '__main__': main(*sys.argv[1:])
