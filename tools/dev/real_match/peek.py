"""peek.py NAME ADDR BYTES: that memory in the first state and in every kept one"""
import sys,glob,struct,subprocess,numpy as np
n,va,size=sys.argv[1],int(sys.argv[2],16),int(sys.argv[3],0); d='states/%s/'%n
def page(maps,va):
    for l in open(maps):
        b,s,o,k=[int(x,16) for x in l.split()[:3]]+[int(l.split()[3])]
        if b<=va<b+s: return o+va-b,k
    return None
base=np.memmap(d+'mem.bin',np.uint8,'r'); N=len(base)
def read(f):
    o=page(f[:-4]+'.maps' if f.endswith('.zst') else d+'native_maps.txt',va)
    if o is None: return None
    if not f.endswith('.zst'): return bytes(base[o[0]:o[0]+size])
    z=subprocess.Popen(['zstd','-dcf',f],stdout=subprocess.PIPE).stdout; c,fr=struct.unpack('<QQ',z.read(16)); at=np.frombuffer(z.read(8*c),np.int64); p=o[0]//4096
    if p<N//4096:
        i=np.searchsorted(at,p)
        if i>=len(at) or at[i]!=p: return bytes(base[o[0]:o[0]+size])
        skip=int(i)
    else: skip=c+p-N//4096
    left=skip*4096
    while left: left-=len(z.read(min(left,1<<24)))
    return z.read(4096)[o[0]%4096:][:size]
fs=[d+'mem.bin']+sorted(glob.glob(d+'later_*.zst')); R=[read(f) for f in fs]
for i in range(0,size,4):
    v=[r[i:i+4] if r else None for r in R]
    w=[struct.unpack('<I',x)[0] if x else None for x in v]; fl=[struct.unpack('<f',x)[0] if x else 0 for x in v]
    if any(w): print('+%03x'%i,' '.join('%08x'%x for x in w[:9]),'| ',' '.join('%.6g'%x for x in fl[:6]) if all(1e-9<abs(x)<1e9 or x==0 for x in fl) else '', '' if len(set(w))==1 else ' CHANGES')
