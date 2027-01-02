# mem.py: the match owner's state and step of the running PES (read only)
import struct,subprocess,sys
p=subprocess.check_output(['pgrep','-x','PES2021.exe'],text=True).split()[0]; m=open('/proc/%s/mem'%p,'rb',0)
def r(a,n): m.seek(a); return m.read(n)
o=struct.unpack('<Q',r(0x1437F89E0,8))[0]
print('%x %x'%tuple(r(o+0x28,2)) if o else 'none')
# mem.py wait STATE [STEP]: until the owner is there
import time
if len(sys.argv)>2:
    t=time.time(); w=[int(x,16) for x in sys.argv[2:]]
    while time.time()-t<100:
        o=struct.unpack('<Q',r(0x1437F89E0,8))[0]
        if o and list(r(o+0x28,len(w)))==w: print('there after %.1f s'%(time.time()-t)); break
        time.sleep(0.05)
    else: print('NOT there')
