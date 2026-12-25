# x.py VA...: callers (E8/E9) and rip-relative / qword references of an address, with the function they lie in (.pdata)
import sys,os,struct,bisect,numpy as np
B=0x140000000
m=np.memmap(os.environ['PES_EXE'],dtype=np.uint8,mode='r'); raw=m
pe=struct.unpack_from('<I',m,0x3c)[0]; ex=struct.unpack_from('<II',m,pe+24+112+8*3)
pd=np.frombuffer(m[ex[0]:ex[0]+ex[1]//12*12],dtype='<u4').reshape(-1,3); pd=pd[pd[:,0]>0]; order=np.argsort(pd[:,0]); pd=pd[order]
st=pd[:,0].tolist()
def fn(rva):
    i=bisect.bisect_right(st,rva)-1
    return '%x'%(B+st[i]) if i>=0 and rva<pd[i,1] else '?'
END=0x2540000
code=np.asarray(m[:END])
rel=None
def refs(va):
    t=va-B; out=[]
    n=END-5
    d=(code[1:n+1].astype(np.uint32)|(code[2:n+2].astype(np.uint32)<<8)|(code[3:n+3].astype(np.uint32)<<16)|(code[4:n+4].astype(np.uint32)<<24)).view(np.int32) if refs.d is None else refs.d
    refs.d=d
    pos=np.arange(n,dtype=np.int64)
    hit=np.nonzero(d+pos+5==t)[0]
    for h in hit:
        k={0xE8:'call',0xE9:'jmp'}.get(int(code[h]),'rip')
        out.append('%s %x in %s'%(k,B+h,fn(h)))
    return out
refs.d=None
if __name__=='__main__':
    for a in sys.argv[1:]:
        va=int(a,16); print(a,'(fn %s)'%fn(va-B)); r=refs(va); print('  '+'; '.join(r[:40]), len(r))
