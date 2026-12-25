# page.py: docs/atlas/<object>.md out of notes/<object>.md
# A note file is the page itself with the table written short: under the line "@fields" each line is
#     field-pattern | status | unit | what it does
# (* in a pattern stands for any text; the first pattern that fits a field takes it). Type, offsets and the reading
# functions are filled in from the reader search, so they cannot drift from the image.
# Use: PES_EXE=... DT18_MAP=... DT18_READS=reads.json python3 page.py NOTES_DIR OUT_DIR [object...]
import sys, os, re, json, fnmatch
MAP = json.load(open(os.environ['DT18_MAP'])); READS = json.load(open(os.environ['DT18_READS']))
STATUS = {'live': 'live', 'off': 'read, switched off', 'dead': 'no reader found', 'gated': 'read, no effect at stock', 'void': 'read, result unused', 'open': 'not explained yet'}
def runs(fields):
    """groups name[0], name[1].. of the same tail into one row"""
    out = []; seen = {}
    for f in fields:
        k = re.sub(r'\[\d+\]', '[]', f['name'])
        if '[' in f['name'] and k in seen: seen[k].append(f)
        else:
            g = [f]; out.append((k, g))
            if '[' in f['name']: seen[k] = g
    return out
def place(g, q):
    """+0x10, or +0x10+0x20i+0x4j for a list with even steps; a plain list of offsets for an uneven one"""
    o = {tuple(map(int, re.findall(r'\[(\d+)\]', f['name']))): f[q] for f in g}
    if None in o.values(): return '?'
    first = min(o); s = '+0x%x' % o[first]
    if len(o) == 1: return s
    step = []
    for d in range(len(first)):
        k = tuple(x + (e == d) for e, x in enumerate(first)); step.append(o[k] - o[first] if k in o else 0)
    if any(o[k] != o[first] + sum(t * (x - y) for t, x, y in zip(step, k, first)) for k in o): return ', '.join('+0x%x' % v for v in o.values())
    return s + ''.join('+0x%x%s' % (t, 'ijkl'[d]) for d, t in enumerate(step) if t)
def shape(k, g):
    """name[] -> name[0..5]"""
    ix = [tuple(map(int, re.findall(r'\[(\d+)\]', f['name']))) for f in g]
    for d in range(len(ix[0])):
        v = sorted({x[d] for x in ix}); k = k.replace('[]', '[%s]' % (v[0] if len(v) == 1 else '%d..%d' % (v[0], v[-1])), 1)
    return k
def build(name, text):
    fs = READS[name]; rows = []; used = set(); spec = []
    head, _, rest = text.partition('@fields\n'); body, _, tail = rest.partition('@end\n')
    sec = []
    for l in body.split('\n'):
        if not l.strip(): continue
        if l.startswith('#'): sec.append((l, [])); continue
        p = [x.strip() for x in l.split('|', 3)]
        if len(p) != 4 or p[1] not in STATUS: raise SystemExit('%s: bad line: %s' % (name, l))
        if not sec: sec.append(('', []))
        spec.append((p, len(sec) - 1)); sec[-1][1].append(len(spec) - 1)
    hit = {}
    for k, g in runs(fs):
        for i, (p, s) in enumerate(spec):
            if fnmatch.fnmatchcase(k, p[0].replace('[', '[[]') if '[' in p[0] else p[0]): hit.setdefault(i, []).append((k, g)); break
        else: raise SystemExit('%s: no line for %s' % (name, k))
    for i, (p, s) in enumerate(spec):
        if i not in hit: raise SystemExit('%s: line fits no field: %s' % (name, p[0]))
    out = [head.rstrip('\n'), ''] if head.strip() else []
    n = {k: 0 for k in STATUS}
    for title, idx in sec:
        if title: out += [title, '']
        out += ['| field | type, unit | in file | in memory | state | read by | what it does |', '|---|---|---|---|---|---|---|']
        for i in idx:
            p = spec[i][0]
            for j, (k, g) in enumerate(hit[i]):
                a, z = g[0], g[-1]; r = sorted({x for f in g for x in f['readers']}); nm = shape(k, g)
                if p[1] == 'dead' and r and '(!)' not in p[3]: raise SystemExit('%s: %s marked dead but read by %s' % (name, k, r))
                if p[1] in ('live', 'off', 'gated', 'void') and not r and '(!)' not in p[3]: raise SystemExit('%s: %s marked live, no reader' % (name, k))
                n[p[1]] += 1
                span = lambda q: place(g, q)
                out.append('| `%s` | %s%s | %s | %s | %s | %s | %s |' % (nm, a['type'], ', ' + p[2] if p[2] else '', span('blob'), span('obj'), STATUS[p[1]],
                    ', '.join('`%s`' % x for x in r[:6]) + (' and %d more' % (len(r) - 6) if len(r) > 6 else '') if r else '-', (p[3] if j == 0 else 'as the row above').replace('(!)', '').strip()))
        out.append('')
    out.append(tail.strip('\n')); return '\n'.join(out).rstrip('\n') + '\n', n
if __name__ == '__main__':
    src, dst = sys.argv[1:3]; res = {}
    for f in sorted(os.listdir(src)):
        n = f[:-3]
        if f.endswith('.md') and n in READS:
            t, c = build(n, open(os.path.join(src, f)).read()); res[n] = c
            if len(sys.argv) < 4 or n in sys.argv[3:]: open(os.path.join(dst, f), 'w').write(t)
    json.dump(res, open(os.path.join(src, 'counts.json'), 'w')); print(res)
