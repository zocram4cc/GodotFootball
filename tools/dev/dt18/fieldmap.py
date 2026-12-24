# fieldmap.py: runs PES's own factory, JSON loader and record loader of every constant object under unicorn
# -> map.json: {object: {index, cxx, vt, size, fields:[[path, type, struct off, blob off]]}}
import os, sys, struct, mmap, json, bisect
import image as im
from unicorn import *; from unicorn.x86_const import *
import registry as reg, records as recs
IB = im.IB; N = len(im.I) & ~0xfff
F = open(os.environ['PES_EXE'], 'rb'); M = mmap.mmap(F.fileno(), 0, flags=mmap.MAP_PRIVATE, prot=mmap.PROT_READ | mmap.PROT_WRITE)
import ctypes
uc = Uc(UC_ARCH_X86, UC_MODE_64)
uc.mem_map_ptr(IB, N, UC_PROT_ALL, ctypes.addressof(ctypes.c_char.from_buffer(M)))
HEAP, STK, RET, NODE, BLOB = 0x10000000, 0x20000000, 0x30000000, 0x40000000, 0x50000000
uc.mem_map(HEAP, 0x400000); uc.mem_map(STK, 0x200000); uc.mem_map(RET, 0x1000); uc.mem_map(NODE, 0x2000000); uc.mem_map(BLOB, 0x100000)
uc.mem_map(0, 0x1000)
R = lambda r: uc.reg_read(r)
W = uc.reg_write
ALLOC, KEY, IDX, F64, U32, BOOL = 0x1403fb410, 0x1403842a0, 0x1403841e0, 0x140384750, 0x140384810, 0x1403846d0
st = {}
STOCK = os.environ.get('DT18_FILES', 'stock')   # a folder with the nine constant_*.bin of dt18
def ret(rax=None, xmm=None):
    sp = R(UC_X86_REG_RSP); W(UC_X86_REG_RIP, struct.unpack('<Q', uc.mem_read(sp, 8))[0]); W(UC_X86_REG_RSP, sp + 8)
    if rax is not None: W(UC_X86_REG_RAX, rax)
    if xmm is not None: W(UC_X86_REG_XMM0, struct.unpack('<Q', struct.pack('<d', xmm))[0])
def node(path):
    st['nodes'].append(path); p = NODE + 0x20 * len(st['nodes']); return p
def nm(p): return st['nodes'][(p - NODE) // 0x20 - 1] if p > NODE and p<NODE+0x2000000 else '?%x' % p
def cstr(p):
    b = bytes(uc.mem_read(p, 160)); return b[:b.index(0)].decode('latin1')
def tag(path, t):
    st['tags'].append((path, t)); return len(st['tags'])
def hook(u, a, sz, _):
    if a == ALLOC:
        p = st['heap']; n = R(UC_X86_REG_RDX) & 0xffffffff; st['heap'] = (p + n + 0x1f) & ~0xf; st['alloc'].append((p, n)); ret(p)
    elif a == KEY: ret(node(nm(R(UC_X86_REG_RCX)) + '.' + cstr(R(UC_X86_REG_RDX))))
    elif a == IDX or a == IDX + 0x10: ret(node(nm(R(UC_X86_REG_RCX)) + '[%d]' % (R(UC_X86_REG_RDX) & 0xffffffff)))
    elif a == F64: ret(0, float(tag(nm(R(UC_X86_REG_RCX)), 'f32')))
    elif a == U32: ret(tag(nm(R(UC_X86_REG_RCX)), 'u32'))
    elif a == BOOL: st['pend'] = nm(R(UC_X86_REG_RCX)); st['bools'] = st.get('bools', 0) + 1; tag(st['pend'], 'bool'); ret(1)
    elif NODEFN.get(a): NODEFN[a]()
    elif st['mode'] == 'json' and 0x140383000 <= a < 0x140386000 and a not in st['seen']:
        st['seen'].add(a); st['log'].append('unknown json fn %x node %s' % (a, nm(R(UC_X86_REG_RCX))))
NODEFN = {}
def wr(u, acc, a, sz, v, _):
    o = a - st['obj']
    if 0 <= o < st['n']:
        v &= (1 << (8 * sz)) - 1; st['writes'].append((o, sz, v, len(st['tags'])))
def rdh(u, acc, a, sz, v, _):
    st['reads'].append((a - BLOB, sz))
def call(f, *a, heap=None):
    sp = STK + 0x1f0000 - 0x28; uc.mem_write(sp, struct.pack('<Q', RET)); W(UC_X86_REG_RSP, sp)
    for r, v in zip((UC_X86_REG_RCX, UC_X86_REG_RDX, UC_X86_REG_R8, UC_X86_REG_R9), a): W(r, v)
    uc.emu_start(f, RET, count=5000000); 
    if R(UC_X86_REG_RIP) != RET: raise RuntimeError('stopped at %x' % R(UC_X86_REG_RIP))
    return R(UC_X86_REG_RAX)
uc.hook_add(UC_HOOK_CODE, hook, begin=0x140383000, end=0x140386000)
uc.hook_add(UC_HOOK_CODE, hook, begin=ALLOC, end=ALLOC)
def fresh(heap=HEAP): st.update(heap=heap, alloc=[], nodes=[], tags=[], writes=[], reads=[], log=[], seen=set(), mode='', obj=0, n=0, blobn=0)
def vtof(name):
    c = name[0].upper() + name[1:]; t = im.find(('.?AV%s@constant@@' % c).encode() + b'\0')
    for td in t:
        r = struct.pack('<I', td - 16 - IB)
        for a in im.find(r, 4):
            col = a - 12
            if im.u32(col) == 1 and im.u32(col + 20) == col - IB:
                for p in im.find(struct.pack('<Q', col), 8): return p + 8
    raise RuntimeError('no vtable for ' + name)
def fetch(u, acc, a, sz, v, _):
    st['log'].append('extern %x' % a); return False
def run(i, name, fac, blob):
    out = {'index': i, 'factory': '%x' % fac}
    fresh(); uc.mem_write(HEAP, b'\0' * 0x40000)
    try: o = call(fac); n = max(k for p, k in st['alloc'] if p == o); vt = struct.unpack('<Q', uc.mem_read(o, 8))[0]
    except (UcError, RuntimeError) as e:   # packed factory: the class by name, a roomy object
        out['packed_factory'] = str(e); vt = vtof(name); n = max([k for p, k in st['alloc']] or [0]) or 0x1000; o = HEAP + 0x40000; fresh(HEAP + 0x50000)
        uc.mem_write(o, struct.pack('<Q', vt) + b'\0' * (n - 8))
    s = [im.u64(vt + 8 * k) for k in range(4)]
    out.update(cxx=n, vt='%x' % vt, cls=im.cls(vt), slots=['%x' % x for x in s])
    # which slots: the JSON one calls KEY, the record one reads the blob
    for k in (0, 1, 2):
        if not IB < s[k] < IB + N: continue
        for mode in ('json', 'blob'):
            fresh(st['heap']); st.update(mode=mode, obj=o, n=n); uc.mem_write(BLOB, blob.ljust(0x20000, b'\0'))
            # only try what is plausible: a json loader with a blob crashes and vice versa
            h = uc.hook_add(UC_HOOK_MEM_WRITE, wr, begin=o, end=o + n - 1); h2 = uc.hook_add(UC_HOOK_MEM_READ, rdh, begin=BLOB, end=BLOB + 0x1ffff)
            try:
                root = node('') if mode == 'json' else BLOB
                call(s[k], o, root); ok = True
            except (UcError, RuntimeError) as e: ok = False; err = str(e)
            uc.hook_del(h); uc.hook_del(h2)
            if not ok: out.setdefault('errs', []).append([k, mode, err, '%x' % R(UC_X86_REG_RIP), im.dis(R(UC_X86_REG_RIP), 1)])
            if mode == 'json' and st['tags']:
                out['json'] = '%x' % s[k]; out['jlog'] = st['log'] + ([] if ok else ['ERR ' + err])
                used = {}; L = []
                for off, sz, v, nt in st['writes']:
                    if sz == 4:
                        f = struct.unpack('<f', struct.pack('<I', v))[0]
                        t = int(f) if f >= 1 and f == int(f) and f < 1e6 and st['tags'][min(int(f), len(st['tags'])) - 1][1] == 'f32' else v if 1 <= v <= len(st['tags']) else 0
                        if t and t <= len(st['tags']): L.append([st['tags'][t - 1][0], st['tags'][t - 1][1], off]); used[t] = 1; continue
                    if sz == 1 and nt and st['tags'][nt - 1][1] == 'bool' and nt not in used: L.append([st['tags'][nt - 1][0], 'bool', off]); used[nt] = 1; continue
                    out.setdefault('jodd', []).append([off, sz, hex(v), nt])
                out['fields'] = L; out['unused'] = [t for j, t in enumerate(st['tags']) if j + 1 not in used]
                break
            if mode == 'blob' and ok and len(st['reads']) > 0 and len([w for w in st['writes']]) > 0:
                out['rec'] = '%x' % s[k]; m = {}
                # pair each write with the most recent reads: verified below by a second, perturbed run
                out['blobw'] = len(st['writes']); st['w1'] = list(st['writes']); rec_s = s[k]; out['_rec'] = s[k]
    if '_rec' in out:
        # perturb: give every dword its own mark; blob pointers (values that point into the blob and 16-aligned) stay
        f = out.pop('_rec'); M0 = {}
        def runblob(b):
            fresh(st['heap']); st.update(mode='blob', obj=o, n=n); uc.mem_write(BLOB, b.ljust(0x20000, b'\0')); uc.mem_write(o + 8, b'\0' * (n - 8))
            call(f, o, BLOB); return bytes(uc.mem_read(o, n))
        base = runblob(blob); mp = {}
        for k in range(len(blob)):
            pass
        # one bit per blob byte over 17+ runs: flip coded sets of bytes, skipping dwords that change nothing or crash
        dws = [k for k in range(0, len(blob) & ~3, 4)]
        ptr = set()
        for k in dws:
            v = struct.unpack_from('<I', blob, k)[0]
            if v and v % 16 == 0 and 16 <= v < len(blob) and any(True for _ in (0,)): ptr.add(k)
        out['maybeptr'] = len(ptr)
        good = [k for k in range(len(blob)) if (k & ~3) not in ptr]
        bits = max(1, len(blob).bit_length()); code = [0] * n; touched = [0] * n
        allflip = bytearray(blob)
        for k in good: allflip[k] ^= 0x01
        try:
            af = runblob(bytes(allflip))
            for b in range(bits):
                x = bytearray(blob)
                for k in good:
                    if k >> b & 1: x[k] ^= 0x01
                y = runblob(bytes(x))
                for j in range(8, n):
                    if y[j] != base[j]: code[j] |= 1 << b
            out['smap'] = {j: code[j] for j in range(8, n) if af[j] != base[j]}
        except (UcError, RuntimeError) as e: out['serr'] = str(e)
    return out
if __name__ == '__main__':
    B = {}
    for d in os.listdir(STOCK):
        for k, v in recs.recs(STOCK + '/' + d).items(): B[k[:-2]] = (d, v)
    only = set(sys.argv[1:]); res = json.load(open('map.json')) if os.path.exists('map.json') else {}
    for i, n, f in reg.table():
        n2 = n.split('/')[-1][:-5]
        if only and n2 not in only: continue
        if not only and (n2.startswith('blockDebug') and n2 != 'blockDebug' or n2.startswith('demoarea') and n2 != 'demoarea_st000'): continue
        if n2 not in B: print(n2, 'no record'); continue
        try: r = run(i, n2, f, B[n2][1])
        except Exception as e: print(n2, 'FAIL', str(e), '%x' % R(UC_X86_REG_RIP), im.dis(R(UC_X86_REG_RIP),2)); continue
        r['file'] = B[n2][0]; r['blob'] = len(B[n2][1]); res[n2] = r
        print(i, n2, r['cls'], 'cxx', r['cxx'], 'json', r.get('json'), 'rec', r.get('rec'), 'fields', len(r.get('fields', [])), 'unused', len(r.get('unused', [])), 'odd', len(r.get('jodd', [])), 'smap', len(r.get('smap', {})), r.get('serr'), r.get('jlog'), flush=True)
    json.dump(res, open('map.json', 'w'))
