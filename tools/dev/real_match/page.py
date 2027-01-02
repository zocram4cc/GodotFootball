"""The open pages of PES's menus, out of the running game's memory: names, state (10: takes orders), and the side selection's pads."""
import os,struct
class Menu:
    def __init__(s,pid): s.fd=os.open('/proc/%d/mem'%pid,os.O_RDONLY)
    def r(s,a,n):
        try: b=os.pread(s.fd,n,a)
        except (OSError,OverflowError): b=b''
        return b+bytes(n-len(b))
    def q(s,a): return struct.unpack('<Q',s.r(a,8))[0]
    def i(s,a): return struct.unpack('<I',s.r(a,4))[0]
    def name(s,t):
        n=t+8; l,room=s.q(n+0x10),s.q(n+0x18)
        return s.r(n if room<0x10 else s.q(n),l).decode('latin1') if 0<l<100 else ''
    def tasks(s):
        out=[]; seen=set()
        def walk(first,d):
            t=first
            while t and t not in seen and len(seen)<3000:
                seen.add(t); out.append((t,d)); c=s.q(t+0x40)
                if c and d<30: walk(c,d+1)
                t=s.q(t+0x48)
                if t==first: break
        m=s.q(0x143704E88)
        for root in range(3): walk(s.q(m+0x28+8*root),0) if m else None
        return out
    def pages(s): return [(s.name(t),s.i(s.q(t+0x78)+0x54),t) for t,d in s.tasks() if s.q(s.q(t))==0x141FA0F90 and s.name(t)]
    def pad(s,page,n=0):
        b=s.q(page+0x90+8*n); return dict(connected=s.r(b+0x90,1)[0],side=s.i(b+0xA4),allowed=s.i(b+0xA8),coach=s.r(b+0xB8,1)[0])
if __name__=='__main__':
    import subprocess,sys,time
    p=int(subprocess.check_output(['pgrep','-x','PES2021.exe'],text=True).split()[0]); M=Menu(p); last=None; end=time.time()+float(sys.argv[1]) if len(sys.argv)>1 else 0
    while True:
        g=[(n,st) for n,st,t in M.pages()]
        if g!=last: print(time.strftime('%H:%M:%S'),g,flush=True); last=g
        for n,st,t in M.pages():
            if 'ide' in n: print('   ',n,M.pad(t),flush=True)
        if time.time()>end: break
        time.sleep(0.2)
