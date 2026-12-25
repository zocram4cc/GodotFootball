# image.py: the unpacked PES image (PES_EXE) as flat memory. Image helpers: dis VA [n], ptr VA... (8-byte pointers to it), calls VA... (E8/E9 sites), vt VA (the class and slot of a table entry)
import os,sys,struct,mmap,re
IB=0x140000000; F=open(os.environ['PES_EXE'],'rb'); I=mmap.mmap(F.fileno(),0,access=mmap.ACCESS_READ)
def rd(va,n): return bytes(I[va-IB:va-IB+n])
def u64(va): return struct.unpack('<Q',rd(va,8))[0]
def u32(va): return struct.unpack('<I',rd(va,4))[0]
def find(b,al=1):
    r=[]; p=I.find(b)
    while p>=0:
        if p%al==0: r.append(IB+p)
        p=I.find(b,p+1)
    return r
def calls(t,lo=0x1000,hi=0x2530000):
    c=I[lo:hi]; r=[]
    for m in re.finditer(rb'[\xe8\xe9]',c):
        p=m.start()
        if p+5<=len(c) and lo+p+5+int.from_bytes(c[p+1:p+5],'little',signed=True)==t-IB: r.append((IB+lo+p,'%X'%c[p]))
    return r
def cls(vt):
    try:
        col=u64(vt-8)
        if not IB<col<IB+len(I) or u32(col)!=1 or u32(col+20)!=col-IB: return None
        n=rd(IB+u32(col+12)+16,120).split(b'\0')[0].decode('latin1'); return n
    except Exception: return None
def slot(p):
    for k in range(0,200):
        c=cls(p-8*k)
        if c: return '%s slot %d (+0x%x)'%(c,k,8*k)
def dis(va,n=60):
    import capstone as c
    md=c.Cs(c.CS_ARCH_X86,c.CS_MODE_64); return ['%X %s %s'%(i.address,i.mnemonic,i.op_str) for _,i in zip(range(n),md.disasm(rd(va,n*12),va))]
if __name__=='__main__':
    m=sys.argv[1]
    if m=='dis': print('\n'.join(dis(int(sys.argv[2],16),int(sys.argv[3]) if len(sys.argv)>3 else 60)))
    for a in sys.argv[2:] if m!='dis' else ():
        v=int(a,16)
        if m=='ptr': print(a,[('%X'%p,slot(p)) for p in find(struct.pack('<Q',v),8)])
        if m=='calls': print(a,['%X %s'%x for x in calls(v)])
        if m=='vt': print(a,slot(v))
