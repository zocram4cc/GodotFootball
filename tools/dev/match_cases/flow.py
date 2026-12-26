# flow.py PROGRAM STATE FRAMES [ORDERS] [args...]: the stoppage's step, scene and holds of a saved match, one line at each change
import os, sys
sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__)); SCRATCH = os.environ['GF_SCRATCH']
sys.path[:0] = [HERE, os.path.dirname(HERE)]
import sys, os, struct, subprocess, json, mmap
import soak
from st import State
prog, state, frames = sys.argv[1], sys.argv[2], int(sys.argv[3]); orders = sys.argv[4] if len(sys.argv) > 4 and sys.argv[4] != '-' else None
s = State(state); f = open(state + '/mem.bin', 'rb'); m = mmap.mmap(f.fileno(), 0, prot=mmap.PROT_READ)
def va(off):
    for a, z, o in s.r:
        if o <= off < o + z: return a + off - o
MC = None; at = m.find(struct.pack('<Q', 0x1425984C0))
while at >= 0:
    v = va(at)
    if v and (v < 0x140000000 or v > 0x145000000):
        try:
            fl = s.q(v + 0x38)
            if fl and s.b(fl + 0x8f0) < 30 and s.d(fl + 0x878) <= 0x48: MC = v; break
        except Exception: pass
    at = m.find(struct.pack('<Q', 0x1425984C0), at + 8)
F = s.q(MC + 0x38); G = s.q(0x1436F3DC8); DC = s.q(G + 0x1A8); MI = s.q(G + 0x270)
print('MatchControl %x Flow %x DC %x MI %x' % (MC, F, DC, MI))
at_ = json.loads(subprocess.run([os.path.join(SCRATCH, 'layout')], capture_output=True, text=True).stdout)
env = dict(os.environ)
if orders: env['PES_COACH_PLAY'] = orders
p = subprocess.Popen(['nice', '-n', '19', prog, state, os.environ['PES21_ROOT'] + '/PES2021.exe', os.environ['PES21_ROOT'], *sys.argv[5:]], stdout=subprocess.PIPE, stderr=open(os.environ.get('ERR', '/dev/null'), 'w'), stdin=subprocess.DEVNULL, env=env)
g0 = s.d(0x14373EA80)
mem = soak.Memory(p.pid); last = None; n = 0
def rep(mem,OW):
    r=mem(OW+0x138,'Q')
    return (hex(r),mem(r+8,'B'),mem(r+9,'B'),mem(r+10,'B'),mem(r+0x348,'Q')!=0,mem(r+0x350,'Q')!=0) if r else 0
POKE=os.environ.get('POKE')
def poke(mem,pid):
    G=mem(0x1436F3DC8,'Q'); w=open('/proc/%d/mem'%pid,'r+b',0); side=0
    between=lambda e,h: mem(mem(G+e+0x28*side-8,'Q')+0x10,'Q')+h
    sq=between(0x1978,8); tm=between(0x1928,4); n=mem(sq+4,'I'); man=sq+0xA8+0x128*n
    if mem(0x1436F3DC8,'Q') and not int(num)%200: print('KEEPER',num,n,'shirt',mem(man+0xB6,'H'),'left',mem(tm+0x8d,'B'),'hurt',mem(man+4+0x14,'I'),'off',mem(man+1,'B'))
    os.pwrite(w.fileno(),b'\0',tm+0x8d)
    os.pwrite(w.fileno(),struct.pack('<I',1),man+4+0x14) if POKE=='hurt' else os.pwrite(w.fileno(),b'\1',man+1)
scenes = set(); CO, CS, CW = at_['coach'], at_['side'], 0
while n < frames:
    b = p.stdout.read(at_['size'])
    if len(b) < at_['size']: print('ended', p.wait()); break
    n += 1; num = struct.unpack_from('<I', b, at_['number'])[0]
    st = b[at_['debug.owner_state']]; stp = b[at_['debug.owner_step']]; sc = soak.text(b[at_['debug.scene_file']:][:64])
    try:
        i = mem(F + 0x8f0, 'B'); steps = [mem(F + 0x878 + 4 * k, 'i') for k in range(20)]
        OW=mem(0x1437F89E0,'Q'); V=mem(mem(mem(0x1436F3DC8,'Q')+0x268,'Q')+0x10,'Q')+8; now = dict(plan=(mem(OW+0x110,'I'),mem(OW+0x118,'I')), victim=mem(V+0x1594,'i'), chg=tuple((b[CO+CS*k+1],b[CO+CS*k+3]) for k in (0,1)), inj=tuple((j,mem(V+0x1748+j,'B')) for j in range(22) if mem(V+0x1748+j,'B')), owner=(st, stp), rep=rep(mem,OW), dbg=tuple(b[at_['debug.owner_state']+2:at_['debug.owner_state']+5]), idx=i, step=hex(steps[i]) if i < 20 else '?', sub=mem(F + 0x8f2, 'B'), hold=round(mem(F + 0x868, 'f'), 2), demo=hex(mem(F + 0x1e0, 'Q')), scene=hex(mem(F, 'i') & 0xffffffff), st=mem(F + 0x1d8, 'i'), go=mem(F+0x1d4,'B'), abort=mem(F+0x1d5,'B'), kind=mem(F+0x1d0,'i'), d1d4=(mem(mem(F+0x1e0,'Q')+0x1d4,'i'),mem(mem(F+0x1e0,'Q')+0x1d8,'i')) if mem(F+0x1e0,'Q') else 0, sync=tuple('%x/%x/%x/%x'%(mem(0x1436f4ed0+72*k+8,'H'),mem(0x1436f4ed0+72*k+12,'I'),mem(0x1436f4ed0+72*k+16,'I'),mem(0x1436f4ed0+72*k+20,'H')) for k in range(3)), req=hex(mem(F + 0x6d8, 'i') & 0xffffffff),
                   started=mem(F + 0x6d8 + 0xc, 'B'), dc=(hex(mem(DC, 'i') & 0xffffffff), mem(DC + 0x88, 'i'), mem(DC + 0x8c, 'B')) if DC else 0, file=sc[-40:])
        extra = 'cnt %d gate %d list %s' % (mem(F + 0x900, 'i'), mem(F + 0x6d8 + 8, 'i'), ' '.join(hex(x)[2:] for x in steps if x != 0x48))
    except Exception as e: now = dict(e=repr(e)[:90], tb=e.__traceback__.tb_lineno); extra = ''
    try:
        R=mem(mem(0x1437F89E0,'Q')+0x138,'Q')
        if R and num%16==0 and mem(R+8,'B')==4: print('R',num,'kind',mem(R+10,'B'),mem(R+11,'B'),'end',mem(R+0x288,'H'),mem(R+0x28a,'H'),'begin',mem(R+0x284,'H'),mem(R+0x286,'H'),'now',mem(R+0x31c,'H'),mem(R+0x31e,'H'),'speed %.3f fps %.2f base %.2f'%(mem(R+0x310,'f'),mem(R+0x314,'f'),mem(R+0x18,'f')),'l',[round(mem(R+4*i,'f'),2) for i in (0x9e,0x9f,0xc0,0xc1,0xc2,0xc3,0xc6)])
    except Exception as e: print(e)
    if num>=int(os.environ.get('UNITS','999999')) and num%8==0:
        M=mem(0x1436F5118,'Q'); r=mem(mem(0x1437F89E0,'Q')+0x138,'Q'); J=mem(M+8+0x50*11+0x30,'Q'); fm=lambda a:[hex(mem(a+8*z,'Q')) for z in range(20)]
        print('JJ',num,[hex(mem(J+4*z,'I')) for z in range(8,68)] if J else 0); print('J',num,[ (hex(q),fm(q)) for q in [mem(J+0x18,'Q'),mem(J+0x20,'Q'),mem(J+0x28,'Q')] if J]) if J else print('J',num,0)
        o=[(k,mem(M+8+0x50*k+0x30,'Q')) for k in range(3,21)]; print('U',num,[(k,hex(q),hex(mem(q,'Q')) if q>0x10000 else '',[hex(mem(q+8*z,'Q')) for z in range(1,12)] if q>0x10000 else '') for k,q in o if q])
    if POKE and num>=29900: poke(mem,p.pid)
    if now != last: print(num, ' '.join('%s=%s' % (k, v) for k, v in now.items() if last is None or v != last.get(k)), extra, flush=True); last = now
OW=mem(0x1437F89E0,'Q'); R=mem(OW+0x138,'Q'); V=mem(R,'Q') if R else 0
if R: print('VT', hex(V), [hex(mem(V+8*i,'Q')) for i in range(16)]); print('OBJ', [hex(mem(R+4*i,'I')) for i in range(0,0x60)])
print('last', num, now, extra); p.kill()
