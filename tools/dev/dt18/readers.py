"""readers.py: who reads each dt18 field in the PES 2021 image.

A may-analysis over the machine code (capstone + numpy, PES_EXE = the unpacked image): every call of the constant
registry's getters with a known index yields a pointer to that object; the pointer is followed through registers,
stack slots, calls and returns, and every memory operand based on it is a read of (object, struct offset).
Needs map.json from fieldmap.py (names and struct offsets, out of PES's own loaders).
Use: python3 readers.py OBJECT...      prints per field the functions and instructions that read it.
What it cannot see: pointers kept in other structures (listed in ESC), indices known only at run time (NOIDX) and
virtualised code.
"""
import os,sys,struct,json,bisect,re,time
import numpy as np
from collections import Counter
from capstone import *
from capstone.x86 import *
import image as im
A=np.frombuffer(im.I,dtype=np.uint8)
MAPFILE=os.environ.get('DT18_MAP','map.json')

def build():
    S_,T_,O_=[],[],[]
    LN=len(A)
    for s in range(0,LN-5,1<<26):
        e=min(LN,s+(1<<26)+4); seg=A[s:e]; idx=np.nonzero((seg[:-4]==0xe8)|(seg[:-4]==0xe9))[0]
        rel=(seg[idx+1].astype(np.uint32)|seg[idx+2].astype(np.uint32)<<8|seg[idx+3].astype(np.uint32)<<16|seg[idx+4].astype(np.uint32)<<24).astype(np.int32).astype(np.int64)
        t=idx+s+5+rel; ok=(t>=0)&(t<LN)
        S_.append((idx+s)[ok]);T_.append(t[ok]);O_.append(seg[idx][ok])
    return np.concatenate(S_),np.concatenate(T_),np.concatenate(O_)

RS,RT,RO=build(); od=np.argsort(RT,kind='stable'); RSo,RTo,ROo=RS[od],RT[od],RO[od]

def crefs(va):
    t=va-im.IB; i=np.searchsorted(RTo,t); j=np.searchsorted(RTo,t+1); return sorted((im.IB+int(x),int(y)) for x,y in zip(RSo[i:j],ROo[i:j]))

pdB=np.frombuffer(im.I,dtype='<u4',count=0x1d1000//12*3,offset=0x3ac5000).reshape(-1,3); pdB=pdB[pdB[:,0]>0]
PD=[(int(a),int(b),int(u)) for a,b,u in pdB]; PD.sort(); PS=[p[0] for p in PD]

def chunk(va):
    r=va-im.IB; i=bisect.bisect_right(PS,r)-1
    while i>=0 and i>bisect.bisect_right(PS,r)-4:
        if PD[i][0]<=r<PD[i][1]: return PD[i]
        i-=1
    return None

def primary(va):
    p=chunk(va)
    if not p: return None
    for _ in range(20):
        u=p[2]
        if u+4>len(A): return im.IB+p[0]
        fl=int(A[u])>>3
        if not fl&4: return im.IB+p[0]
        cnt=(int(A[u+2])+1)&~1; q=struct.unpack_from('<III',im.I,u+4+2*cnt); p=q
    return im.IB+p[0]

funcstart=primary
md=Cs(CS_ARCH_X86,CS_MODE_64); md.detail=True
IC={}

def ins(va):
    i=IC.get(va)
    if i is None:
        i=next(md.disasm(im.rd(va,16),va),None); IC[va]=i or 0
    return i or None

GET={0x141e5d4c0,0x141e5ca20}
CHKSTK=0x14159fb70

R64={}
for fam in ('ax','bx','cx','dx'):
    for n_ in ('r'+fam,'e'+fam,fam,fam[0]+'l',fam[0]+'h'): R64[n_]='r'+fam
for fam in ('si','di','bp','sp'):
    for n_ in ('r'+fam,'e'+fam,fam,fam+'l'): R64[n_]='r'+fam
for k in range(8,16):
    for s_ in ('','d','w','b'): R64['r%d%s'%(k,s_)]='r%d'%k
E_=frozenset()
VOL=('rax','rcx','rdx','r8','r9','r10','r11')
RD={}; ESC=set(); NOIDX=set(); ICALL=set(); RETOBJ={}; MEMO={}; SITE={}; GWRAP={}; MAXI=60000
OVR={0x1408ac5fd:7,0x1409f8d8c:0x3e}   # indices that follow from the branch before the call
# numbers that come from the match: +0x1c and +0x20 of its settings are the table of the stadium (all alike, 112 stands for them), 140A42F40 the tutorial's
OVR.update(dict.fromkeys((0x14047606a,0x140476e79,0x14047724c,0x1404b790b,0x1404b98fe,0x1407332d9,0x140791fc3,0x140793dd0,0x1407e3758,0x1407e58c1,0x1407edf6b,0x140943f22,0x1409ef5d0,
  0x140a0bd67,0x142178498,0x1404b6468,0x1404b8369,0x1405aea01,0x140927193,0x14143be26),112)); OVR.update({0x1404c9ee5:199,0x1421750b4:199})
FX={}; FXM={}; THIS={}   # objects a function stores behind its arguments; functions that return their first argument

def rn(i,r): return R64.get(i.reg_name(r)) if r else None

def shift(v,d):
    o=set()
    for x in v:
        if x[0]=='c': o.add(('c',(x[1]+d)&0xffffffffffffffff))
        elif x[0]=='s': o.add(('s',x[1]+d))
        elif x[0]=='r': o.add(('r',x[1],x[2]+d))
        elif x[0]=='o': o.add(('o',x[1],x[2]+d,x[3]))
    return frozenset(o)
def norm(v):
    os_=[x for x in v if x[0]=='o']
    if len(v)>24:
        by={}
        for x in os_: by.setdefault(x[1],[]).append(x[2])
        return frozenset(('o',k,min(l),1) for k,l in by.items())
    return v

def jtab(a):
    # look back for: lea rB,[rip..image base]; mov(e/zx) rX,[rB+rI*4+T]; add; jmp    (bound by cmp imm / ja)
    f=chunk(a); 
    if not f: return []
    L=[]; p=im.IB+f[0]
    while p<a:
        i=ins(p)
        if i is None: break
        L.append(i); p+=i.size
    L=L[-14:]; T=None; bound=None; byt=None
    for i in L:
        if i.mnemonic=='cmp' and len(i.operands)==2 and i.operands[1].type==X86_OP_IMM: bound=i.operands[1].imm
        if i.mnemonic in('mov','movzx') and i.operands[1].type==X86_OP_MEM and i.operands[1].mem.index:
            M=i.operands[1].mem
            if M.scale==4 and i.operands[1].size==4 and M.disp>0x1000: T=im.IB+M.disp
            elif i.operands[1].size==1 and M.disp>0x1000: byt=im.IB+M.disp
    if T is None: return []
    if bound is None or bound>400: bound=64
    if byt: n=max(im.rd(byt,bound+1))+1
    else: n=bound+1
    o=[]
    for k in range(n):
        t=im.IB+im.u32(T+4*k)
        if chunk(t) and abs(t-a)<0x40000: o.append(t)
        else: break
    return o

def argset(st,sp,tail):
    """what a function gets when called now: objects in registers and stack slots, and behind the pointers in the first four; tail: entered by a jump"""
    ar={q:frozenset(y for y in st.get(q,E_) if y[0]=='o' or (y[0]=='c' and q in('rdx','rcx','r8','r9'))) for q in('rcx','rdx','r8','r9')}
    spv=[y[1] for y in sp if y[0]=='s']; lo=0x28 if tail else 0x20
    if len(spv)==1:
        for k,v in list(st.items()):
            if isinstance(k,tuple) and k[0]=='st' and spv[0]+lo<=k[1]<spv[0]+lo+0x60:
                v2=frozenset(y for y in v if y[0]=='o')
                if v2: ar[('st',k[1]-spv[0]+0x28-lo)]=v2
    for q in PR:
        for y in st.get(q,E_):
            if y[0] in 'sr':
                base=y[-1]; tg='st' if y[0]=='s' else 'rg'
                for k,v in list(st.items()):
                    if isinstance(k,tuple) and k[0]==tg and (tg=='st' or k[1]==y[1]) and base<=k[-1]<base+0x800:
                        v2=frozenset(z for z in v if z[0]=='o')
                        if v2: ar[('rg',q,k[-1]-base)]=ar.get(('rg',q,k[-1]-base),E_)|v2
    return ar

def analyze(f,args=None,depth=0):
    """args: dict reg->val plus ('st',off)->val"""
    args={k:v for k,v in (args or {}).items() if v}
    key=(f,akey(args))
    if key in MEMO: return MEMO[key]
    MEMO[key]=E_
    if depth>12: ESC.add(('depth',f)); return E_
    st0={'rsp':frozenset([('s',0)])}
    for k in PR: st0[k]=frozenset([('r',k,0)])
    EF={}
    for k,v in args.items(): st0[k]=(v|st0.get(k,E_)) if k in PR else v
    IN={f:st0}; work=[f]; ret=set(); vis={}; n=0
    while work:
        a=work.pop(); st=dict(IN[a]); 
        while True:
            n+=1
            if n>MAXI: ESC.add(('big',f)); work=[]; break
            vis[a]=vis.get(a,0)+1
            i=ins(a)
            if i is None or i.mnemonic in('int3','ud2'): break
            nx=a+i.size; m=i.mnemonic; ops=i.operands
            def ea(op):
                M=op.mem; b=rn(i,M.base); x=rn(i,M.index)
                if i.reg_name(M.base)=='rip' if M.base else False: return frozenset([('c',(nx+M.disp)&0xffffffffffffffff)])
                bv=st.get(b,E_) if b else frozenset([('c',0)]); xv=st.get(x,E_) if x else None
                if x is None: return shift(bv,M.disp)
                o=set()
                cx=[y[1] for y in xv if y[0]=='c'] if xv else []
                for y in bv:
                    if y[0]=='o':
                        if len(cx)>0 and len(cx)<9 and len(cx)==len(xv):
                            for c in cx: o.add(('o',y[1],y[2]+M.disp+((c+(1<<63))%(1<<64)-(1<<63))*M.scale,y[3]))
                            if len(cx)>1 or M.base: o.add(('o',y[1],y[2]+M.disp,1))
                        else: o.add(('o',y[1],y[2]+M.disp,1))
                    elif y[0]=='c' and cx and M.base: 
                        for c in cx[:8]: o.add(('c',(y[1]+M.disp+c*M.scale)&0xffffffffffffffff))
                    elif y[0]=='s' and cx and len(cx)==1: o.add(('s',y[1]+M.disp+cx[0]*M.scale))
                if xv and M.scale==1:
                    for y in xv:
                        if y[0]=='o':
                            cb=[z[1] for z in bv if z[0]=='c'] if M.base else [0]
                            if len(cb)==1: o.add(('o',y[1],y[2]+M.disp+((cb[0]+(1<<63))%(1<<64)-(1<<63)),y[3]))
                            else: o.add(('o',y[1],y[2]+M.disp,1))
                return frozenset(o)
            # record memory accesses
            memv=None
            for oi,op in enumerate(ops):
                if op.type==X86_OP_MEM and m not in('lea','nop','prefetchnta','prefetcht0'):
                    memv=ea(op)
                    for y in memv:
                        if y[0]=='o':
                            wr = op.access&CS_AC_WRITE and not op.access&CS_AC_READ
                            RD.setdefault((y[1],y[2],op.size),set()).add((f,a,m+(' W' if wr else ''),y[3]))
            targets=[]
            if m=='call' and ops[0].type==X86_OP_IMM and ops[0].imm==CHKSTK: pass   # makes room for a big frame; changes no register but r10, r11
            elif m=='call':
                op=ops[0]; r=E_; sp=st.get('rsp',E_)
                if op.type==X86_OP_IMM:
                    t=op.imm; 
                    if t in GET:
                        ids=[y[1] for y in st.get('rdx',E_) if y[0]=='c'] or ([OVR[a]] if a in OVR else [])
                        SITE.setdefault(a,set()).update(c&0xffffffff for c in ids)
                        if ids: r=frozenset(('o',c&0xffffffff,0,0) for c in ids)
                        else: NOIDX.add((f,a))
                    else:
                        ar=argset(st,sp,False)
                        taint=any(y[0]=='o' for v in ar.values() for y in v)
                        if taint: r=analyze(t,ar,depth+1)
                        if t in FX or taint:
                            for (q,o_),v in list(FXM.get((t,akey(ar)),{}).items() if taint else FX[t].items()):
                                for y in st.get(q,E_):
                                    if y[0]=='s': st[('st',y[1]+o_)]=st.get(('st',y[1]+o_),E_)|v
                                    elif y[0]=='r':
                                        kk=('rg',y[1],y[2]+o_); st[kk]=st.get(kk,E_)|v; EF[(y[1],y[2]+o_)]=EF.get((y[1],y[2]+o_),E_)|v
                        if taint: pass
                        elif t in RETOBJ: r=RETOBJ[t]
                        elif t in THIS: r=THIS[t]
                        elif t in GWRAP: # wrapper taking the index in some arg
                            q=GWRAP[t]; ids=[y[1] for y in st.get(q,E_) if y[0]=='c']
                            if ids: r=frozenset(('o',c&0xffffffff,0,0) for c in ids)
                        # stack address args carrying objects
                        for q in('rcx','rdx','r8','r9'):
                            for y in st.get(q,E_):
                                if y[0]=='s':
                                    for k,v in st.items():
                                        if False: ESC.add(('stackstruct',f,a,t))
                else:
                    if any(y[0]=='o' for q in('rcx','rdx','r8','r9') for y in st.get(q,E_)): ICALL.add((f,a))
                ARG0={q:frozenset(w for w in st.get(q,E_) if w[0] in 'sr') for q in PR}
                for q in VOL: st.pop(q,None)
                if r:
                    r2=set()
                    for y in r:
                        if y[0]=='r':
                            for w in ARG0.get(y[1],E_): r2|=shift(frozenset([w]),y[2])
                        else: r2.add(y)
                    if r2: st['rax']=frozenset(r2)
            elif m=='ret':
                ret|=st.get('rax',E_); break
            elif m=='jmp':
                op=ops[0]
                if op.type==X86_OP_IMM:
                    t=op.imm
                    spv=st.get('rsp',E_)
                    if t in GET:
                        ids=[y[1] for y in st.get('rdx',E_) if y[0]=='c']
                        SITE.setdefault(a,set()).update(c&0xffffffff for c in ids)
                        if ids: ret|=frozenset(('o',c&0xffffffff,0,0) for c in ids)
                        else: NOIDX.add((f,a))
                        break
                    if spv==frozenset([('s',0)]) and t!=f and t<0x14252E800 and funcstart(t)==t and funcstart(a)!=t:
                        ar=argset(st,spv,True); taint=any(y[0]=='o' for v in ar.values() for y in v)
                        if taint: ret|=analyze(t,ar,depth+1)
                        for (q,o_),v in list(FXM.get((t,akey(ar)),{}).items() if taint else FX.get(t,{}).items()):
                            for y in st.get(q,E_):
                                if y[0]=='r': EF[(y[1],y[2]+o_)]=EF.get((y[1],y[2]+o_),E_)|v
                        if taint: pass
                        elif t in RETOBJ: ret|=RETOBJ[t]
                        break
                    nx=t
                else:
                    # jump table: mov ecx,[base+idx*4+tab]; add; jmp
                    for t in jtab(a): targets.append(t)
                    nx=None
            elif m[0]=='j' or m in('loop',):
                if ops and ops[0].type==X86_OP_IMM: targets.append(ops[0].imm)
            elif m=='mov' or m=='movsxd' or m=='movzx' or m=='movsx' or m in('movabs','movq'):
                d,s_=ops[0],ops[1]
                if s_.type==X86_OP_REG: v=st.get(rn(i,s_.reg),E_)
                elif s_.type==X86_OP_IMM: v=frozenset([('c',s_.imm&0xffffffffffffffff)])
                else:
                    v=E_
                    for y in memv or E_:
                        if y[0]=='s': v|=st.get(('st',y[1]),E_)
                        elif y[0]=='r': v|=st.get(('rg',y[1],y[2]),E_)
                if d.type==X86_OP_REG:
                    q=rn(i,d.reg)
                    if q: 
                        if d.size<4 and m=='mov': v=E_ if d.size<4 else v
                        st[q]=v
                else:
                    if any(y[0]=='o' for y in v):
                        if not any(y[0] in 'sr' for y in memv): ESC.add(('store',f,a))
                        for y in memv:
                            if y[0]=='r': EF[(y[1],y[2])]=EF.get((y[1],y[2]),E_)|frozenset(z for z in v if z[0]=='o'); st[('rg',y[1],y[2])]=v
                    for y in memv:
                        if y[0]=='s': st[('st',y[1])]=v
                        elif y[0]=='r': st[('rg',y[1],y[2])]=v
            elif m=='lea':
                q=rn(i,ops[0].reg); st[q]=norm(ea(ops[1]))
            elif m in('add','sub') and ops[0].type==X86_OP_REG:
                q=rn(i,ops[0].reg); v=st.get(q,E_)
                if ops[1].type==X86_OP_IMM: 
                    v=shift(v,ops[1].imm if m=='add' else -ops[1].imm)
                    v=frozenset(y for y in v if y[0]!='c' or y[1]<4096 or y[1]>im.IB)
                else:
                    w=st.get(rn(i,ops[1].reg),E_) if ops[1].type==X86_OP_REG else E_
                    if len(w)==1 and next(iter(w))[0]=='c' and any(y[0] in 'sr' for y in v): c=next(iter(w))[1]; st[q]=shift(v,c if m=='add' else -c); v=None
                    if v is not None: v=frozenset(('o',y[1],y[2],1) for y in (v|(w if m=='add' else E_)) if y[0]=='o')
                if v is not None: st[q]=norm(v)
            elif m in('xor',) and len(ops)==2 and ops[0].type==X86_OP_REG and ops[1].type==X86_OP_REG and ops[0].reg==ops[1].reg:
                q=rn(i,ops[0].reg)
                if q: st[q]=frozenset([('c',0)])
            elif m=='inc' or m=='dec':
                q=rn(i,ops[0].reg) if ops[0].type==X86_OP_REG else None
                if q: st[q]=E_
            elif m=='push':
                sp=st.get('rsp',E_); v=st.get(rn(i,ops[0].reg),E_) if ops[0].type==X86_OP_REG else E_
                st['rsp']=shift(sp,-8)
                for y in st['rsp']: st[('st',y[1])]=v
            elif m=='pop':
                sp=st.get('rsp',E_); q=rn(i,ops[0].reg) if ops[0].type==X86_OP_REG else None
                if q:
                    v=E_
                    for y in sp:
                        if y[0]=='s': v|=st.get(('st',y[1]),E_)
                    st[q]=v
                st['rsp']=shift(sp,8)
            elif m.startswith('cmov'):
                q=rn(i,ops[0].reg)
                if ops[1].type==X86_OP_REG: st[q]=st.get(q,E_)|st.get(rn(i,ops[1].reg),E_)
                else:
                    v=E_
                    for y in memv or E_:
                        if y[0]=='s': v|=st.get(('st',y[1]),E_)
                    st[q]=st.get(q,E_)|v
            elif m in('cmp','test','nop','ucomiss','comiss'): pass
            elif m=='xchg':
                if ops[0].type==X86_OP_REG and ops[1].type==X86_OP_REG:
                    p_,q=rn(i,ops[0].reg),rn(i,ops[1].reg); st[p_],st[q]=st.get(q,E_),st.get(p_,E_)
            else:
                if m=='leave': st.pop('rsp',None)
                else:
                    for op in ops:
                        if op.type==X86_OP_REG and op.access&CS_AC_WRITE:
                            q=rn(i,op.reg)
                            if q: st.pop(q,None)
                    if m.startswith('rep'): 
                        if any(y[0]=='o' for y in st.get('rsi',E_)):
                            for y in st['rsi']:
                                if y[0]=='o': RD.setdefault((y[1],y[2],0),set()).add((f,a,m,1))
                    for q in {'cdqe':('rax',),'cwde':('rax',),'cdq':('rdx',),'cqo':('rdx',),'mul':('rax','rdx'),'div':('rax','rdx'),'idiv':('rax','rdx')}.get(m,('rax','rdx') if m=='imul' and len(ops)==1 else ()): st.pop(q,None)
            st={k:v for k,v in st.items() if v}
            if nx is not None: targets.append(nx)
            follow=None
            for t in targets:
                old=IN.get(t)
                if old is None: IN[t]=dict(st); new=True
                else:
                    new=False; mg=old
                    for k,v in st.items():
                        ov=old.get(k,E_)
                        if not v<=ov:
                            if not new: mg=dict(old); new=True
                            mg[k]=norm(ov|v)
                    if new and vis.get(t,0)>40: new=False
                    IN[t]=mg
                if new:
                    if t==nx and follow is None: follow=t
                    else: work.append(t)
            if follow is None: break
            a=follow; st=dict(IN[a])
    r=frozenset(y for y in ret if y[0] in 'or'); MEMO[key]=r; FXM[key]=EF
    return r
def akey(args): return tuple(sorted((str(k),tuple(sorted(map(str,(y for y in v if y[0] in 'oc'))))) for k,v in args.items() if v))
sites=[(x,t) for t in GET for x,o in crefs(t)]
fs={}
for x,t in sites: fs.setdefault(funcstart(x),[]).append(x)

t0=time.time()

def runall():
    t0=time.time(); done=set(); todo=[f for f in fs if f and f<0x14252E800]
    while todo:
        f=todo.pop()
        if f in done: continue
        done.add(f); r=analyze(f); e={k:v for k,v in FXM.get((f,()),{}).items() if v}; push=False
        ro=frozenset(y for y in r if y[0]=='o')
        if ro and f not in RETOBJ: RETOBJ[f]=ro; push=True
        if e and FX.get(f)!=e: FX[f]=e; push=True; THIS[f]=frozenset(y for y in r if y[0]=='r')
        if push:
            for x,o_ in crefs(f):
                g=funcstart(x)
                if g: MEMO.pop((g,()),None); done.discard(g); todo.append(g)
        if time.time()-t0>250: print('time',len(todo)); break
    return done
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import registry
OBJ={i:n.split('/')[-1][:-5] for i,n,f in registry.table()}
MAP=json.load(open(MAPFILE)) if os.path.exists(MAPFILE) else {}

def cover(name):
    idx=MAP[name]['index']; r=[(k[1],max(k[2],1),s) for k,s in RD.items() if k[0]==idx]; F=MAP[name]['fields']; H=[{} for _ in F]
    grp={}
    for j,(p,t,off) in enumerate(F): grp.setdefault(re.sub(r'\[\d+\]','[]',p),[]).append(j)
    for ro,rs,s in r:
        for j,(p,t,off) in enumerate(F):
            if ro<=off<ro+rs:
                for x in s:
                    H[j].setdefault(x[0],set()).add(x[1:])
                    if x[3] and '[' in p:
                        for q in grp[re.sub(r'\[\d+\]','[]',p)]: H[q].setdefault(x[0],set()).add(x[1:])
    return [(p,t,off,H[j]) for j,(p,t,off) in enumerate(F)]
def show(name,maxf=6):
    out=[]
    for p,t,off,hit in cover(name):
        s=' '.join('%x@%s'%(f&0xffffffffff,','.join('%x%s%s'%(a&0xffff,'' if mm in('movss','mov','movsd','mulss','subss','addss') else ':'+mm,'*' if vv else '') for a,mm,vv in sorted(h))) for f,h in sorted(hit.items()))
        out.append('%x %s %s: %s'%(off,p[1:],t,s or '--'))
    return '\n'.join(out)

def before(a,n):
    f=chunk(a); p=im.IB+f[0]; L=[]
    while p<=a:
        i=ins(p); 
        if not i: p+=1; continue
        L.append(p); p+=i.size
    return L[-n:]

def dis(va,n=60,end=None):
    o=[]; a=va
    while n>0:
        i=ins(a); 
        if not i: break
        t=i.op_str.replace(' ptr','').replace('qword','q').replace('dword','d').replace('byte','b').replace('xmmword','x')
        m=re.search(r'\[rip ([+-]) (0x[0-9a-f]+)\]',t)
        if m:
            gg=a+i.size+int(m[1]+m[2],16); s='<%X'%gg
            if 0x14252f000<=gg<0x14339b000:
                raw=im.rd(gg,4); s+='=%.7g'%struct.unpack('<f',raw)
                if t.startswith('xmm') and i.mnemonic.endswith('sd'): s+=' d%.7g'%struct.unpack('<d',im.rd(gg,8))
            t=t.replace(m[0],s+'>')
        o.append('%X %s %s'%(a,i.mnemonic,t)); a+=i.size; n-=1
        if i.mnemonic=='int3': break
    return '\n'.join(o)

XR={X86_REG_XMM0:0,X86_REG_XMM1:1,X86_REG_XMM2:2,X86_REG_XMM3:3}
PR={'rcx':0,'rdx':1,'r8':2,'r9':3}
IAT={}; SIG={}
FLT1={'sqrtf','cosf','sinf','acosf','asinf','atanf','expf','logf','tanf'}; FLT2={'atan2f','powf'}

def xty(i,op):
    m=i.mnemonic
    if m.endswith('ss') : return 'float'
    if m.endswith('sd') and m!='movsd' or m=='movsd': return 'double'
    return 'float'

def params(f,depth=0):
    if f in SIG: return SIG[f]
    SIG[f]={'p':{}, 'ret':None}; P={}
    n_=IAT.get(f)
    if n_ in FLT1: SIG[f]={'p':{0:'float'},'ret':'float'}; return SIG[f]
    if n_ in FLT2: SIG[f]={'p':{0:'float',1:'float'},'ret':'float'}; return SIG[f]
    if n_ : SIG[f]={'p':None,'ret':None}; return SIG[f]
    seen={}; work=[(f,frozenset(list(PR)+['x0','x1','x2','x3']),(('rsp',0),))]; cnt=0
    def use(k,t):
        if P.get(k) in (None,'undefined8') : P[k]=t
        elif t in('longlong',) and P[k]=='int': P[k]=t
    while work and cnt<12000:
        a,live,al=work.pop()
        while True:
            old=seen.get(a)
            if old is not None and live<=old[0]: break
            seen[a]=((live|old[0]) if old else live,0); B=dict(al); live=seen[a][0]; cnt+=1
            i=ins(a)
            if i is None or i.mnemonic in('int3','ud2') or cnt>12000: break
            m=i.mnemonic; nx=a+i.size; ops=i.operands; L=set(live); T=[]
            zero = m in('xor','xorps','pxor','sub') and len(ops)==2 and ops[0].type==1 and ops[1].type==1 and ops[0].reg==ops[1].reg
            if m!='call':
              for oi,op in enumerate(ops):
                if op.type==X86_OP_REG and not zero:
                    if op.access&CS_AC_READ or (m.startswith('push')):
                        q=rn(i,op.reg)
                        if q in PR and q in live: use(PR[q],{8:'longlong',4:'int',2:'short',1:'char'}[op.size] if m not in('push',) else 'longlong')
                        if op.reg in XR and 'x%d'%XR[op.reg] in live: use(XR[op.reg],xty(i,op))
                elif op.type==X86_OP_MEM:
                    for r in(op.mem.base,op.mem.index):
                        q=rn(i,r) if r else None
                        if q in PR and q in live: use(PR[q],'longlong' if r==op.mem.base else 'longlong')
                    if op.mem.base and rn(i,op.mem.base) in B and op.access&CS_AC_READ and m!='lea' and op.size<16:
                        o=op.mem.disp+B[rn(i,op.mem.base)]
                        if o>=0x28 and o<0x80 and o%8==0 and not op.mem.index:
                            use((o-8)//8,{'movss':'float','comiss':'float','mulss':'float','addss':'float','subss':'float','ucomiss':'float'}.get(m,{8:'longlong',4:'int',2:'short',1:'char',16:'undefined8'}.get(op.size,'int')))
              for op in ops:
                if op.type==X86_OP_REG and (op.access&CS_AC_WRITE or zero):
                    q=rn(i,op.reg); L.discard(q)
                    if op.reg in XR: L.discard('x%d'%XR[op.reg])
            NB=dict(B); d=rn(i,ops[0].reg) if ops and ops[0].type==1 else None
            if m=='push': NB['rsp']=B.get('rsp',0)-8
            elif m=='pop':
                NB['rsp']=B.get('rsp',0)+8; NB.pop(d,None)
            elif m in('sub','add') and d in B:
                if ops[1].type==2: NB[d]=B[d]+(ops[1].imm if m=='add' else -ops[1].imm)
                elif d!='rsp': NB.pop(d)
            elif m=='mov' and d and ops[1].type==1 and rn(i,ops[1].reg) in B and ops[0].size==8: NB[d]=B[rn(i,ops[1].reg)]
            elif m=='lea' and d and rn(i,ops[1].mem.base) in B and not ops[1].mem.index: NB[d]=B[rn(i,ops[1].mem.base)]+ops[1].mem.disp
            elif m=='call':
                for q in VOL: NB.pop(q,None)
            elif d and ops[0].access&CS_AC_WRITE and d in NB: NB.pop(d)
            al=tuple(sorted(NB.items())); sp=NB.get('rsp')
            if m=='call' or (m=='jmp' and ops[0].type==X86_OP_IMM and ops[0].imm<0x14252E800 and funcstart(ops[0].imm)==ops[0].imm and ops[0].imm!=f and sp==0 and chunk(a) and im.IB+chunk(a)[0]!=ops[0].imm):
                if ops[0].type==X86_OP_IMM and depth<6:
                    s=params(ops[0].imm,depth+1)
                    for k,t in (s['p'] or {}).items():
                        if k<4:
                            q=['rcx','rdx','r8','r9'][k]
                            if t in('float','double'):
                                if 'x%d'%k in live: use(k,t)
                            elif q in live: use(k,t)
                if m=='jmp': break
                L-={'rcx','rdx','r8','r9','x0','x1','x2','x3'}
            if m=='ret': break
            if m=='jmp':
                if ops[0].type==X86_OP_IMM: T=[ops[0].imm]
                else: T=jtab(a)
                nx=None
            elif m[0]=='j': T=[ops[0].imm] if ops[0].type==X86_OP_IMM else []
            live=frozenset(L)
            for t in T: work.append((t,live,al))
            if nx is None: break
            a=nx
    SIG[f]={'p':P,'ret':SIG[f]['ret']}
    return SIG[f]

def retvote(f,maxn=40):
    V=Counter()
    for x,o in crefs(f)[:400]:
        if o!=0xe8 or not chunk(x) or ins(x) is None: continue
        a=x+5; hav={'rax','x0'}; k=0
        while hav and k<25:
            i=ins(a); k+=1
            if i is None or i.mnemonic in('call','ret','jmp','int3'): break
            z=i.mnemonic in('xor','xorps') and len(i.operands)==2 and i.operands[0].type==1 and i.operands[1].type==1 and i.operands[0].reg==i.operands[1].reg
            for op in i.operands:
                if z: break
                if op.type==X86_OP_REG and op.access&CS_AC_READ:
                    if rn(i,op.reg)=='rax' and 'rax' in hav: V[{8:'longlong',4:'int',2:'short',1:'char'}[op.size]]+=1; hav=set()
                    elif op.reg==X86_REG_XMM0 and 'x0' in hav: V[xty(i,op)]+=1; hav=set()
                elif op.type==X86_OP_MEM and 'rax' in hav and 'rax' in (rn(i,op.mem.base),rn(i,op.mem.index)): V['longlong']+=1; hav=set()
            for op in i.operands:
                if op.type==X86_OP_REG and (op.access&CS_AC_WRITE or z):
                    if rn(i,op.reg)=='rax': hav.discard('rax')
                    if op.reg==X86_REG_XMM0: hav.discard('x0')
            a+=i.size
        if sum(V.values())>=maxn: break
    return V

def proto(f):
    p=dict(params(f)['p'] or {}); 
    if not p: L=[]
    else:
        mx=max(p); L=[p.get(k,'longlong') if p.get(k)!='undefined8' else 'longlong' for k in range(min(mx,11)+1)]
    v=retvote(f); r='void'
    if v: 
        r=v.most_common(1)[0][0]
        if r=='double' and v['float']: r='float'
        if r in('int','char','short') and v['longlong']: r='longlong'
    return r,L

def callees(f):
    seen=set(); work=[f]; C=set()
    while work and len(seen)<20000:
        a=work.pop()
        while a not in seen:
            seen.add(a); i=ins(a)
            if i is None or i.mnemonic in('int3','ud2','ret'): break
            m=i.mnemonic; nx=a+i.size
            if m=='call' and i.operands[0].type==2: C.add(i.operands[0].imm)
            elif m=='jmp':
                if i.operands[0].type==2:
                    t=i.operands[0].imm
                    if t<0x14252E800 and funcstart(t)==t and t!=f and not(chunk(a) and im.IB+chunk(a)[0]==t): C.add(t); break
                    nx=t
                else:
                    work+=jtab(a); break
            elif m[0]=='j' and i.operands and i.operands[0].type==2: work.append(i.operands[0].imm)
            a=nx
    return C

def ident(p): return re.sub(r'\W+','_',p.strip('.')).strip('_')

if __name__=='__main__':
    DONE=runall()
    for n in sys.argv[1:]: print('##',n); print(show(n))
