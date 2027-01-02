"""parts.py NAME: the first step at which something of the match itself differs: ball, state of play, teams, men, their cards. Left out, as explained in README:
guarded numbers (four copies behind a key from Windows' clock), the unused fourth part of vectors, table ends nobody reads."""
import re,sys,collections
exec(open('look.py').read().split("lim=int")[0])
CMP=sys.argv[3] if len(sys.argv)>3 else 'rec/%s.cmp'%n
GUARD=set(range(0xd4,0xe8,4))|set(range(0x114,0x128,4))|set(range(0x1694,0x16a8,4))|set(range(0x16d4,0x16e8,4))
def real(a):
    w=who(a); m=re.match(r'([a-z]+?)([0-9a-f]*)\+([0-9a-f]+)$',w)
    if not m: return None
    k,i,o=m[1],m[2],int(m[3],16)
    if k=='info': return w if o<0x1800 and not 0x1178<=o<0x1198 else None
    if k=='ball': return w if o<0x4000 else None
    if k=='card': return w if int(i)<22 and o not in GUARD and not 0x1204<=o<0x1218 else None
    if k=='body': return None if int(i)>=22 or o>=0x1100 or (o%16==4 and (0x3c0<=o<0x540 )) or (o%16==0 and 0xa80<=o<0xc00) else w
    if k in('team','side'): return w if o not in(8,0xa268) and o<0xb000 else None  # +8: how many hold the record, a replay among them
    return None
def beside_a_flag(w,a,b):
    """A man's record in a team (0x554 bytes, in two tables) has entries of 16 bytes that begin with a yes or no: of that word PES sets the one byte"""
    m=re.match(r'team\d\+(\w+)$',w); o=int(m[1],16)%0x554 if m else 0
    return bool(m) and (o in range(0x90,0x160,0x10) or o-0x84 in range(0x90,0x160,0x10)) and a[-2:]==b[-2:] and a[-2:] in('00','01')
steps=collections.OrderedDict(); last=0
for l in open('%s'%CMP,errors='replace'):
    m=re.match(r'real: step (\d+): (\w+) ours (\w+) theirs (\w+)',l)
    if m:
        last=int(m[1]); w=real(int(m[2],16))
        if w and not beside_a_flag(w,m[3],m[4]) and not (re.match(r'team\d\+',w) and m[3][-2:]==m[4][-2:]=='01') and not (w.startswith('team') and m[3]=='00000000' and re.match(r'0000[67]f|ffffff00|000000ff$',m[4])) and not (w.startswith('team') and m[4][-4:]=='f901'): steps.setdefault(last,[]).append((w,m[3],m[4]))
    elif l.startswith('real: step') or 'ends before' in l: last=int(re.search(r'step (\d+)',l)[1])
first=next((s for s in steps if any(t in steps for t in range(s+1,s+6))),None)  # a parting that grows
# and one that stays: a word of the match that differs in more than five steps (the end of the run lists how many). Not what PES itself never sets: the goal's event.
UNSET={'info+1688','info+177c'}  # the second: a menu of PES's lies open over the match; its menus are not in our program
lasting=[]
for l in open(CMP,errors='replace'):
    m=re.match(r'real: word (\w+) (\d+) (\d+) (\d+)',l)
    if m and int(m[3])>5:
        w=real(int(m[1],16))
        if w and w not in UNSET and any(w==x[0] for x in steps.get(int(m[2]),[])): lasting.append((int(m[2]),w,int(m[3]),int(m[4])))
if lasting and (not first or min(lasting)[0]<first): first=min(lasting)[0]
print('%s: compared up to step %d; steps with a real difference: %d%s'%(n,last,len(steps),' FIRST %d'%first if first else ''))
for s in list(steps)[:int(sys.argv[2]) if len(sys.argv)>2 else 12]: print(' step',s,len(steps[s]),' '.join('%s %s/%s'%x for x in steps[s][:6]))
if lasting: print(' lasting:',' '.join('%s from %d, %d steps to %d;'%(w,a,k,z) for a,w,k,z in sorted(lasting)[:5]))
