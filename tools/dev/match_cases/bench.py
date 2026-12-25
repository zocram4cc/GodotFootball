import os, sys
sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__)); SCRATCH = os.environ['GF_SCRATCH']
sys.path[:0] = [HERE, os.path.dirname(HERE)]
import sys; from st import State
for d in sys.argv[1:]:
    s=State(d); G=s.q(0x1436F3DC8)
    for side in (0,1):
        sq=s.q(s.q(G+0x1978+0x28*side-8)+0x10)+8; n=s.d(sq+0x2EE8)
        ap=[(k,s.d(sq+4+4*k),list(s.rd(sq+0xA8+0x128*s.d(sq+4+4*k)+0x38,14))) for k in range(min(n,40)) if s.d(sq+4+4*k)<40]
        print(d.split('/')[-1],side,n,[ (k,i,a) for k,i,a in ap if k==0 or a[1]][:6])
