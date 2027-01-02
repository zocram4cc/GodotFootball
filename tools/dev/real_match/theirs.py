import sys,struct
from rec import Rec
name,a,b=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); spots=[x.split(':') for x in sys.argv[4:]]
S={int(l.split()[0],16):int(l.split()[1],16) for l in open('rec/%s.zst.slots'%name)}
import glob
pieces=[f for f in sorted(glob.glob('seg/%s/??????.zst'%name)) if int(f[-10:-4])+1<=a]
r=Rec(pieces[-1] if pieces else 'rec/%s.zst'%name)
for h,t,m in r:
    n=h[0]+1
    if n>b: break
    if n<a: continue
    out=[]
    for sp in spots:
        base,f=(sp+['f'])[:2]; base,off=base.split('+'); ad=(S[int(base[1:],16)] if base[0]=='s' else int(base,16))+int(off.split('*')[0],16); k=int(off.split('*')[1]) if '*' in off else 1
        d=r.at(m,ad,4*k); out.append(' '.join(('%.4g'%x if f=='f' else '%x'%x) for x in struct.unpack('<%d%s'%(k,'f' if f=='f' else 'I'),d)))
    print(n,' | '.join(out))
