"""work.py: the reading desk of the atlas: Ghidra set-up with real signatures, readable decompiles, notes -> pages.

    import work; from work import *          needs PES_EXE, DT18_MAP, DT18_WORK (a scratch folder with stock/ mod/ dec/ v/ notes/)
    DONE = runall(); reads_json()            reader search -> reads.json
    queue([0x1406d9540], 'x')                writes setupx.txt, lx.txt for Atlas.java (analyzeHeadless -postScript Atlas.java SETUP LIST OUT)
    load(OUT); dumpv(DEC)                    readable text in v/ADDRESS.txt
    pages(); readme()                        notes/*.md -> docs/atlas
"""
import collections, inspect, subprocess
from readers import *
import records as recs
S=os.environ['DT18_WORK']; TD=os.path.dirname(os.path.abspath(__file__)); W=os.path.dirname(os.path.dirname(os.path.dirname(TD)))
def sh(c,t=280):
    r=subprocess.run(c,shell=True,capture_output=True,text=True,timeout=t,executable='/bin/bash'); return (r.stdout+r.stderr)
IAT.update({int(k,16):eval(v)[1] for k,v in json.load(open(S+'/iat.json')).items()} if os.path.exists(S+'/iat.json') else {})
EXTRA={}; DEC={}; SIGNED=set(); OP={}
NAMES={5400548544: 'dt18', 5400545824: 'dt18_get', 5400507088: 'simstep', 5379796096: 'wrapAngleAdd', 5379641200: 'posOf'}
KN={5379492400: 'teamOf', 5379492336: 'playerOf', 5387901648: 'abilities', 5426331080: 'G', 5375945712: 'rand', 5375944288: 'ability', 5375962432: 'skill', 5375967024: 'chance', 5379553280: 'ballPos', 5379796288: 'atan2', 5400507088: 'stepsPerSec', 5400507104: 'fps', 5379645584: 'isBit12', 5379645776: 'isBit3', 5379645888: 'isBit4', 5379646208: 'isBit15', 5379646240: 'isBit16or17', 5379646272: 'isKickAct', 5379646544: 'isBit9', 5379646848: 'isBit6', 5379646944: 'isBit5'}
BL={}
for d in ('stock','mod'):
    BL[d]={}
    for f in os.listdir(S+'/'+d):
        for k,v in recs.recs(S+'/%s/%s'%(d,f)).items(): BL[d][k[:-2]]=v

def order():
    return sorted([k for k in MAP],key=lambda k:MAP[k]['index'])

def blobmap(n):
    m=MAP[n]; sm={int(k):v for k,v in m.get('smap',{}).items()}; o=[]; bad=[]
    flat=[p for p,t,_ in m['fields'] if '[' in p or p.count('.')>1]
    for p,t,off in m['fields']:
        b=sm.get(off)
        if b is None and not sm and not flat: b=off-8
        if b is None: bad.append((p,off))
        o.append((p,t,off,b))
    return o,bad

def val(n,b,t,d='stock'):
    bl=BL[d][n]
    if b is None: return None
    return struct.unpack_from('<f',bl,b)[0] if t=='f32' else struct.unpack_from('<I',bl,b)[0] if t=='u32' else bl[b]

def vals(n,filt=None):
    o,bad=blobmap(n); r=[]
    for p,t,off,b in o:
        a,c=val(n,b,t),val(n,b,t,'mod'); f=lambda x:'%.5g'%x if isinstance(x,float) else str(x)
        r.append('%s=%s%s'%(p[1:],f(a) if a is not None else '?','' if a==c else '->'+f(c)))
    return r

def sv(n):
    v={x.split('=')[0]:x.split('=',1)[1] for x in vals(n)}; out=[]
    for p,t,off,hit in cover(n):
        s=' '.join('%x@%s'%(f&0xffffffffff,','.join('%x%s%s'%(a&0xffff,'' if mm in('movss','mov','movsd','mulss','subss','addss') else ':'+mm,'*' if vv else '') for a,mm,vv in sorted(h))) for f,h in sorted(hit.items()))
        out.append('%x %s %s = %s: %s'%(off,p[1:],t,v.get(p[1:],'?'),s or '--'))
    return '\n'.join(out)

def sv2(name,*ns): open(S+'/'+name,'w').write('\n\n'.join('## '+n+'\n'+sv(n) for n in ns))

def reads_json():
    R={}
    for n in order():
        b={p:bb for p,t,o,bb in blobmap(n)[0]}
        R[n]=[{'name':p[1:],'type':t,'obj':off,'blob':b.get(p),'readers':sorted({'%X'%f for f in hit}|set(EXTRA.get(n,{}).get(p[1:],[])))} for p,t,off,hit in cover(n)]
    json.dump(R,open(S+'/reads.json','w')); return R

def fline(f):
    r,p=proto(f); p=list(p)
    for k in range(len(p)):
        ids=OP.get((f,k))
        if ids and len(ids)==1 and p[k]=='longlong':
            j=ids.copy().pop()
            if j!='?' and OBJ.get(int(j)) in MAP and int(j)<200: p[k]=OBJ[int(j)]+'*'
    return 'F|0x%x|%s|%s|%s'%(f,IAT.get(f) or NAMES.get(f,''),r,','.join(p))

def mksetup(fl,path):
    al=set(fl)
    for f in fl: al|=callees(f)
    al-=SIGNED; L=[]
    for f in sorted(al):
        L.append(fline(f))
    SIGNED.update(al); open(path,'w').write('\n'.join(L)+'\n'); return len(L)

def queue(fl,k):
    fl=[f for f in dict.fromkeys(fl) if f not in DEC]
    n=mksetup(fl,S+'/setup%s.txt'%k); open(S+'/l%s.txt'%k,'w').write('\n'.join('0x%x'%f for f in fl)+'\n'); return n,len(fl)

def callers(f): return sorted({funcstart(x) or x for x,o in crefs(f) if x<0x14252E800})

def who(*fs_):
    for f in fs_:
        c=callers(f); h=im.find(struct.pack('<Q',f),8)
        print('%x'%f,'<-',' '.join('%x'%x for x in c),'| vt',' '.join('%x'%x for x in h[:4]))

def load(fn):
    cur=None
    for l in open(fn):
        if l.startswith('==== '): cur=int(l.split()[1],16); DEC[cur]=[]
        elif cur: DEC[cur].append(l.rstrip('\n'))

def bal(s,i):
    d=0
    for j in range(i,len(s)):
        if s[j]=='(': d+=1
        elif s[j]==')':
            d-=1
            if d==0: return j
    return -1

def fabs_(s):
    k='CONCAT44('
    i=0
    while True:
        i=s.find(k,i)
        if i<0: return s
        j=bal(s,i+8)
        if j<0: return s
        body=s[i+9:j]; m=re.search(r'SUB84\(',body)
        if m and '>> 0x20) &' in body:
            e=bal(body,m.end()-1); X=body[m.end():e]; X=re.sub(r',0$','',X.strip()); X=re.sub(r'^\(double\)','',X)
            st_=i-8 if s[max(0,i-8):i]=='(double)' else i
            s=s[:st_]+'abs('+X+')'+s[j+1:]; i=st_
        else: i+=5

def constv(m):
    a=int(m[1],16)
    if 0x14252f000<=a<0x14339b000: 
        f=struct.unpack('<f',im.rd(a,4))[0]; 
        if f==0 or 1e-6<abs(f)<1e7: return '%.6g'%f
    return m[0]

def view(f,lo=0,hi=1000000,save=None):
    L=[]; buf=''
    for l in DEC[f]:
        t=l.strip()
        if not t: continue
        if buf: buf+=(' ' if buf[-1] not in '(' else '')+t
        else: buf=l
        if t[-1] in ';{}:' or t.endswith('*/') or t.startswith('LAB_') or t.startswith('do') and t=='do {' : L.append(buf); buf=''
    if buf: L.append(buf)
    o=[]
    for l in L:
        if re.match(r'^ +(undefined\w*|float|int|longlong|char|bool|uint|double|ulonglong|byte|short|ushort|code|char)\b[^=(]*;$',l) or 'WARNING: Glob' in l: continue
        if re.match(r'^ +\w+ \*+\w+;$',l): continue
        l=re.sub(r'_?DAT_(14[0-9a-f]{7})|_UNK_(14[0-9a-f]{7})',lambda m:constv(re.match(r'(?:.*?)(14[0-9a-f]{7})',m[0])),l)
        l=re.sub(r'FUN_(14[0-9a-f]{7})',lambda m:KN.get(int(m[1],16),NAMES.get(int(m[1],16),'F'+m[1][2:])),l)
        l=l.replace('_DAT_1436f3dc8','G').replace('14_1436f3dc8','G')
        for c in ('(longlong)','(float)','(int)','(ulonglong)','(uint)','(undefined8 *)','(short)','(byte)'): l=l.replace(c,'')
        l=l.replace('longlong','Q').replace('float *','f*').replace('int *','i*').replace('undefined4 *','u*')
        l=fabs_(l)
        l=re.sub(r'\(\*\*\(code \*\*\)\(\*(\w+) \+ (\w+)\)\)\((?:\1)?',r'\1.vt\2(',l); l=re.sub(r'\(\*\*\(code \*\*\)\*(\w+)\)\(\1\)',r'\1.vt0()',l)
        l=re.sub(r"'\\0'",'0',l); l=re.sub(r"'\\x0?([0-9a-f]+)'",r'0x\1',l)
        l=re.sub(r'\*\(f\*\)\((\w+) \+ (0x[0-9a-f]+|\d+)\)',r'\1.f\2',l); l=re.sub(r'\*\((?:i\*|uint \*|u\*)\)\((\w+) \+ (0x[0-9a-f]+|\d+)\)',r'\1.i\2',l); l=re.sub(r'\*\((?:char \*|byte \*|undefined1 \*|bool \*)\)\((\w+) \+ (0x[0-9a-f]+|\d+)\)',r'\1.b\2',l); l=re.sub(r'\*\(Q \*\)\((\w+) \+ (0x[0-9a-f]+|\d+)\)',r'\1.q\2',l); l=re.sub(r'\*\((?:short|ushort) \*\)\((\w+) \+ (0x[0-9a-f]+|\d+)\)',r'\1.w\2',l)
        l=l.replace('fVar','v').replace('iVar','i').replace('lVar','l').replace('uVar','u').replace('cVar','c').replace('pfVar','pf').replace('puVar','pu').replace('bVar','b').replace('dVar','d')
        l=re.sub(r'\((.{3,160}?) \* 100\) / 100',r'(\1)',l)
        n=len(l)-len(l.lstrip()); o.append(' '*(n//2)+l.lstrip())
    r=[]
    for l in o:
        t=l.strip()
        if t=='{' and r: r[-1]+=' {'; continue
        if t=='}' and r and len(r[-1])<170: r[-1]+=' }'; continue
        if r and t.startswith('return') and len(r[-1])<60 : r.append(l); continue
        r.append(l)
    s='\n'.join(r)
    if save: open(save,'w').write(s)
    return '\n'.join(s.split('\n')[lo:hi])

def dumpv(fs_):
    for f in fs_: view(f,save=S+'/v/%x.txt'%f)

def ctx(a,n=14,m_=6):
    L=before(a,n); return ' | '.join(dis(x,1) for x in L)+' || '+' | '.join(dis(a,m_).split('\n')[1:])

def deadlist(path,only=None):
    R=reads_json(); W2=[]; cnt=collections.Counter()
    for n in order():
        if MAP[n]['index']>198 or n=='teamId' or MAP[n]['file'] in('constant_stadium.bin','constant_shootAging.bin','constant_tutorial.bin','constant_tutorialConsole.bin'): continue
        F=R[n]; d=[x for x in F if not x['readers'] and x['blob'] is not None]; cnt[n]=len(d)
        if d and len(d)==len([x for x in F if x['blob'] is not None]): W2.append(n)
        else: W2+=[n+':'+x['name'] for x in d]
    open(path,'w').write('\n'.join(W2)); return cnt

def pages(*a):
    reads_json(); os.makedirs(W+'/docs/atlas',exist_ok=True)
    return sh(f"cd {S}; DT18_MAP={S}/map.json DT18_READS={S}/reads.json python3 {TD}/page.py notes {W}/docs/atlas {' '.join(a)}")

def readme():
    R=json.load(open(S+'/reads.json')); C=json.load(open(S+'/notes/counts.json'))
    head=open(S+'/readme_head.md').read(); L=[]
    docs={}
    for f in os.listdir(W+'/docs/re'):
        if f.endswith('.md') and f not in('LEDGER.md','README.md'):
            t=open(W+'/docs/re/'+f).read()
            for n in R:
                if re.search(r'\b%s\.o\b'%n,t) or (n in('basePosition','defenceMark','spaceRun','subConcept') and re.search(r'\b%s\b'%n,t)): docs.setdefault(n,[]).append(f)
    tot=collections.Counter(); per=collections.OrderedDict()
    for n in order():
        i=MAP[n]['index']
        if i>200: continue
        per.setdefault(MAP[n]['file'],[]).append(n)
    fam={'positionCK':('positionCK, positionCK_4_1 .. _6_3 (10 objects)',10),'positionNone':('positionNone, positionPK_2 .. _5 (5 objects)',5),'blockDebug':('blockDebug, blockDebug01 .. 20 (21 objects)',21),'demoarea_st000':('demoarea_* (83 objects)',83),'tutorialNone':('tutorialNone and the 26 of constant_tutorialConsole',27)}
    for fl,ns in per.items():
        L+=['','### %s'%fl,'','| object | fields | with a reader | live | no effect | no reader | not explained yet | page | older docs |','|---|---|---|---|---|---|---|---|---|']
        for n in ns:
            if re.match(r'positionCK_|positionPK_',n): continue
            F=R[n]; G_=collections.OrderedDict(); [G_.setdefault(re.sub(r'\[\d+\]','[]',x['name']),[]).append(x) for x in F]; k=len(G_); raw=len(F); mult=fam.get(n,('',1))[1]; wr=sum(1 for g in G_.values() if any(x['readers'] for x in g)); c=C.get(n)
            nm=fam[n][0] if n in fam else n
            if c: row=[c['live']+c['gated'],c['off']+c.get('void',0),c['dead'],c['open']]; pg='[%s](%s.md)'%(n,n)
            else: row=['','','',k]; pg='-'
            tot['f']+=k; tot['e']+=row[3] if c else k; tot['w']+=wr
            if c: tot['live']+=row[0]; tot['off']+=row[1]; tot['dead']+=row[2]; tot['pages']+=1
            L.append('| %s | %s | %d | %s | %s | %s | %s | %s | %s |'%(nm,str(k) if k==raw else '%d (%d values)'%(k,raw),wr,*row,pg,', '.join('[%s](../re/%s)'%(x[7:-3] if x.startswith('pes-re-') else x[:-3],x) for x in sorted(docs.get(n,[]))[:4])))
    s=head.replace('@@TOTAL@@','%d fields in all (families counted once); %d explained on %d pages: %d live, %d read without effect, %d without a reader; **%d not explained yet**.'%(tot['f'],tot['f']-tot['e'],tot['pages'],tot['live'],tot['off'],tot['dead'],tot['e'])).replace('@@TABLES@@','\n'.join(L))
    open(W+'/docs/atlas/README.md','w').write(s); return tot
