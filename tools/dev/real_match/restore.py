"""restore.py NAME STEP OUT: the state the recorder kept on the way of NAME at STEP, as a start state of its own in OUT"""
import os,struct,subprocess,sys,numpy as np
H = os.environ['PES_REAL_WORK']; name,step,out=sys.argv[1],int(sys.argv[2]),sys.argv[3]; s='%s/states/%s'%(H,name); l=s+'/later_%06d'%step
os.makedirs(out,exist_ok=True); subprocess.check_call(['cp','--sparse=always','--reflink=auto',s+'/mem.bin',out+'/mem.bin'])
z=subprocess.Popen(['zstd','-dcf',l+'.zst'],stdout=subprocess.PIPE,bufsize=1<<24).stdout
c,f=struct.unpack('<QQ',z.read(16)); at=np.frombuffer(z.read(8*c),np.int64); size=os.path.getsize(s+'/mem.bin')
with open(out+'/mem.bin','r+b') as m:
    i=0
    while i<c:  # neighbours in one go
        j=i+1
        while j<c and at[j]==at[j-1]+1 and j-i<4096: j+=1
        m.seek(int(at[i])*4096); m.write(z.read(4096*(j-i))); i=j
    m.seek(size); m.write(z.read(4096*f))
subprocess.check_call(['cp',l+'.maps',out+'/native_maps.txt']); subprocess.check_call(['cp',l+'.ctx',out+'/native_ctx.bin']); open(out+'/start.txt','w').close()
