# case.py PROGRAM STATE ORDERS LIMIT_s: a match to its end; one line whenever a side's keeper, men on the pitch, changes left, plan, period, score changes
import os, sys
sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__)); SCRATCH = os.environ['GF_SCRATCH']
sys.path[:0] = [HERE, os.path.dirname(HERE)]
import sys,os,json,struct,subprocess,time
import soak
prog,state,orders,limit=sys.argv[1],sys.argv[2],sys.argv[3],float(sys.argv[4]); at=json.loads(subprocess.run([os.path.join(SCRATCH, 'layout')],capture_output=True,text=True).stdout)
p=subprocess.Popen(['nice','-n','19',prog,state,os.environ['PES21_ROOT']+'/PES2021.exe',os.environ['PES21_ROOT'],'--one-match',*sys.argv[6:]],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.STDOUT if 0 else open(sys.argv[5],'w'),env={**os.environ,'PES_COACH_PLAY':orders})
mem=soak.Memory(p.pid); w=soak.Watch(at,mem); t=time.time(); left=False; last=None; num=0
def look():
    G=mem(0x1436F3DC8,'Q'); MI=mem(G+0x270,'Q'); OW=mem(0x1437F89E0,'Q'); r=[]
    between=lambda e,h: mem(mem(G+e-8,'Q')+0x10,'Q')+h
    V=mem(mem(G+0x268,'Q')+0x10,'Q')+8
    for s in (0,1):
        sq=between(0x1978+0x28*s,8); tm=between(0x1928+0x28*s,4); men=[]
        for k in range(11):
            n=mem(sq+4+4*k,'I'); man=sq+0xA8+0x128*n; men.append((n,mem(man+0xB6,'H'),mem(man+4+0x14,'I'),mem(man+1,'B')))
        r.append(dict(keeper=men[0][:2],on=sum(mem(V+0x1748+11*s+k,'B')!=0 for k in range(11)),gone=[m[1] for k,m in enumerate(men) if not mem(V+0x1748+11*s+k,'B')],left=mem(tm+0x8d,'B'),hurt=[m[1] for m in men if m[2]],goal=[(men[k][0],'can' if mem(sq+0xA8+0x128*men[k][0]+0x39,'B') else 'CANNOT') for k in range(11) if mem(V+0x1748+11*s+k,'B') and mem(tm+0x4c00+4*k,'I')==0],bench_keepers=[mem(sq+4+4*k,'I') for k in range(11,23) if mem(sq+0xA8+0x128*mem(sq+4+4*k,'I')+0x39,'B')]))
    return dict(s0=r[0],s1=r[1],plan=(mem(OW+0x110,'I'),mem(OW+0x118,'I')),period=mem(V+0x1168,'I'),stop=mem(V+0x1574,'I'))
while time.time()-t<limit:
    b=p.stdout.read(at['size'])
    if len(b)<at['size']: break
    w.take(b); num=struct.unpack_from('<I',b,at['number'])[0]
    try: now=look()
    except Exception as e: now=dict(e=repr(e)[:100])
    if now!=last: print(num,{k:v for k,v in now.items() if not last or last.get(k)!=v},flush=True); last=now
    if not left and w.over(): left=True; p.stdin.write(b'leave\n'); p.stdin.flush()
r=w.result()
if p.poll() is None and not left: p.kill()
print('END',num,'left',left,'exit',p.wait(),'%.0f s'%(time.time()-t),{k:r[k] for k in ('first','last','score','periods','cards_and_injuries','changes')},r['at_the_end'],flush=True)
