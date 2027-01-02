"""before.py NAME CMP FROM TO: everything that parts in those steps, by object, without the men's poses and leftovers"""
import re,sys
n,f,a,z=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4])
exec(open('look.py').read().split("lim=int")[0].replace("sys.argv[1]",repr(n)))
FADES={}
c={}
for l in open(f,errors='replace'):
    m=re.match(r'real: step (\d+): (\w+) ours (\w+) theirs (\w+)',l)
    if m and a<=int(m[1])<=z:
        v=int(m[2],16); w=who(v)
        if 0x1436f4ed0<=v<0x1436f4fa8: w='cue%d+%x'%((v-0x1436f4ed0)//0x48,(v-0x1436f4ed0)%0x48)
        elif w.startswith('slot') and '+' in w and int(w.split('+')[1],16)>0x40000: w='?'
        if re.match(r'(body\d+\+([45b]|[0-9a-f]{3}$))|slot2[5-9]|team\d\+a268|team\d\+163',w): continue
        c.setdefault(int(m[1]),[]).append('%s(%s) %s/%s'%(w,m[2],m[3],m[4]))
for s in sorted(c): print(s,len(c[s]),' '.join(c[s][:12]))
