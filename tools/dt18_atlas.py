#!/usr/bin/env python3
"""dt18_atlas.py: every dt18 field of your own install with its stock value, its installed value and what it does.

    python3 tools/dt18_atlas.py --pes21-root DIR [--sider] [--only shoot,trap] [--changed] [--out dt18_values.md]
    python3 tools/dt18_atlas.py --check       tests its own parser, needs no install

DIR (or the variable PES21_ROOT) is the folder with PES2021.exe. The files are read through the repo's own reader,
build/apps/pesfmt_dump (--reader for another place); the names, places and meanings come from docs/atlas/*.md. The
result stays on your disk: it holds values of the game and is not to be committed.
"""
import argparse, os, re, struct, subprocess, sys, tempfile, zlib
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FOLDER = 'common/match/constant/'
FILES = ['constant_%s.bin' % n for n in ('player', 'match', 'team', 'positionCK', 'positionPK', 'shootAging', 'stadium', 'tutorial', 'tutorialConsole')]

def records(raw):
    """a constant_*.bin -> {object: bytes}"""
    flat = zlib.decompress(raw[16:]) if raw[3:8] == b'WESYS' else raw   # patches also ship them unpacked
    count, table = struct.unpack_from('<II', flat); out = {}
    for i in range(count):
        off, size, name = struct.unpack_from('<III', flat, table + 12 * i)
        out[flat[name:flat.index(b'\0', name)].decode()[:-2]] = flat[off:off + size]
    return out

def fields(page):
    """the table rows of an atlas page -> [(name, type, unit, [offset], state, meaning)]"""
    out = []
    for line in page.split('\n'):
        c = [x.strip() for x in line.split(' | ')]
        if len(c) != 7 or not c[0].startswith('| `'): continue
        name = c[0][3:].rstrip('`'); typ, _, unit = c[1].partition(', '); place = c[2]
        if place == '?': offs = []
        elif ', ' in place: offs = [int(x, 16) for x in place.split(', ')]
        else:
            m = re.match(r'\+0x([0-9a-f]+)', place); offs = [int(m[1], 16)]
            steps = [int(x, 16) for x in re.findall(r'\+0x([0-9a-f]+)[ijkl]', place)]
            sizes = [int(b) - int(a) + 1 for a, b in re.findall(r'\[(\d+)\.\.(\d+)\]', name)]
            for step, n in zip(steps, sizes): offs = [o + step * k for o in offs for k in range(n)]
        out.append((name, typ, unit, offs, c[4], c[6].rstrip(' |')))
    return out

def value(blob, typ, off):
    if blob is None or off + (1 if typ == 'bool' else 4) > len(blob): return None
    if typ == 'bool': return blob[off]
    return struct.unpack_from('<f' if typ == 'f32' else '<i', blob, off)[0]

def text(v): return '-' if v is None else '%.5g' % v if isinstance(v, float) else str(v)

def dump(reader, root, sider):
    out = {}
    for f in FILES:
        p = subprocess.run([reader, '--pes21-root', root] + ['--sider'] * sider + ['cat', FOLDER + f], capture_output=True)
        if p.returncode or not p.stdout: sys.exit('%s: %s' % (f, p.stderr.decode(errors='replace').strip() or 'not found'))
        out.update(records(p.stdout))
    return out

def check():
    """the parser against a made-up record and page, packed and unpacked"""
    flat = struct.pack('<5I', 1, 8, 32, 16, 20) + b'toy.o\0'.ljust(12, b'\0') + struct.pack('<ff', 1.5, 2.5) + b'\1' + bytes(7)
    for raw in (flat, b'\xff\x10QWESYS' + struct.pack('<II', 0, 0) + zlib.compress(flat)): blob = records(raw)['toy']
    page = '| `a[0..1]` | f32, m | +0x0+0x4i | +0x8+0x4i | live | - | text |\n| `b` | bool | +0x8 | +0x10 | no reader | - | none |'
    got = [(n, [value(blob, t, o) for o in offs]) for n, t, u, offs, s, w in fields(page)]
    assert got == [('a[0..1]', [1.5, 2.5]), ('b', [1])], got

def main():
    if sys.argv[1:] == ['--check']: check(); print('ok'); return
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument('--pes21-root', default=os.environ.get('PES21_ROOT')); a.add_argument('--sider', action='store_true', help='also what sider lays over the archives')
    a.add_argument('--reader', default=os.path.join(HERE, 'build/apps/pesfmt_dump')); a.add_argument('--only', help='object names, with commas')
    a.add_argument('--changed', action='store_true', help='only fields where the installed value differs'); a.add_argument('--out', default='dt18_values.md')
    a = a.parse_args()
    if not a.pes21_root: sys.exit('give --pes21-root or set PES21_ROOT')
    if not os.path.exists(a.reader): sys.exit('%s: build the repo first, or give --reader' % a.reader)
    with tempfile.TemporaryDirectory() as t:   # stock = the same reader on a folder that holds dt18 alone
        os.mkdir(t + '/Data'); os.symlink(os.path.abspath(a.pes21_root) + '/Data/dt18_all.cpk', t + '/Data/dt18_all.cpk')
        stock = dump(a.reader, t, False)
    mine = dump(a.reader, a.pes21_root, a.sider); lines = ['# dt18 of this install', '']; todo = []
    for name in mine:
        page = os.path.join(HERE, 'docs/atlas', name + '.md')
        if a.only and name not in a.only.split(','): continue
        if not os.path.exists(page): todo.append(name); continue
        rows = []
        for fname, typ, unit, offs, state, what in fields(open(page, encoding='utf-8').read()):
            s = ' '.join(text(value(stock.get(name), typ, o)) for o in offs) or '?'; m = ' '.join(text(value(mine[name], typ, o)) for o in offs) or '?'
            if a.changed and s == m: continue
            rows.append('| `%s` | %s | %s | %s | %s | %s |' % (fname, s, m if m != s else '=', unit, state, what))
        if rows: lines += ['## ' + name, '', '| field | stock | installed | unit | state | what it does |', '|---|---|---|---|---|---|'] + rows + ['']
    if todo: lines += ['Not in the atlas yet: ' + ', '.join(todo)]
    open(a.out, 'w', encoding='utf-8').write('\n'.join(lines) + '\n'); print('%s: %d lines' % (a.out, len(lines)))

if __name__ == '__main__': main()
