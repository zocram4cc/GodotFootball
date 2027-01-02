"""look.py NAME [STEP]: what parted, by object"""
import re,sys,bisect
n=sys.argv[1]; S=sorted((int(v,16),int(o,16)) for o,v in (l.split() for l in open('rec/%s.zst.slots'%n.rstrip('ab'))))
name={}
for v,o in S:
    k='slot%x'%o
    for b,t,c in ((0x1928,'team',2),(0x1978,'side',2),(0x19c8,'card',26),(0x1dd8,'body',26)):
        if b<=o<b+c*0x28: k='%s%d'%(t,(o-b)//0x28)
    if o==0x270:k='info'
    if o==0x40:k='ball'
    name.setdefault(v,k)
V=sorted(name)
def who(a):
    i=bisect.bisect(V,a)-1
    return '%s+%x'%(name[V[i]],a-V[i]) if i>=0 else '?'
lim=int(sys.argv[2]) if len(sys.argv)>2 else 10**9
import collections
g=collections.OrderedDict()
KEY='9dce13f5'  # what PES's clock key comes to in our program, where Windows' clock stands still: the numbers PES guards, four copies behind it
guarded=set()
for l in open('rec/%s.cmp'%n,errors='replace'):
    m=re.match(r'real: step (\d+): (\w+) ours (\w+) theirs (\w+)',l)
    if m and m[3]==KEY: guarded|={int(m[2],16)+4*i for i in range(5)}
for l in open('rec/%s.cmp'%n,errors='replace'):
    m=re.match(r'real: step (\d+): (\w+) ours (\w+) theirs (\w+)',l)
    if m and int(m[1])<=lim and int(m[2],16) not in guarded:
        w=who(int(m[2],16)); k=re.sub(r'(\D)\d+\+',r'\1*+',w); g.setdefault((int(m[1]),k),[]).append((w,m[3],m[4]))
for (s,k),v in g.items(): print(s,k,len(v),v[0])
