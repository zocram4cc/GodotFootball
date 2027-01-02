#!/usr/bin/env python3
"""segs.py NAME [JOBS]: the recording NAME in pieces, each from a state the original itself kept to the next one, ours beside it; what parted first in each"""
import glob,os,re,struct,subprocess,sys,numpy as np
from concurrent.futures import ThreadPoolExecutor
H = os.environ['PES_REAL_WORK']; os.chdir(H); sys.path.insert(0,H)
from rec import Rec
name=sys.argv[1]; jobs=int(sys.argv[2]) if len(sys.argv)>2 else 6; PROG=os.environ.get('PROGRAM',H+'/pes_match_real'); tag=os.environ.get('TAG','')
later=sorted(int(f[-11:-5]) for f in glob.glob('states/%s/later_??????.maps'%name)); starts=[0]+[x-1 for x in later]  # the recorder had counted the step when it kept the state
d='seg/'+name; os.makedirs(d,exist_ok=True)
S={int(l.split()[0],16):int(l.split()[1],16) for l in open('rec/%s.zst.slots'%name)}
def split():
    z=subprocess.Popen(['zstd','-dcf','rec/%s.zst'%name],stdout=subprocess.PIPE); n=subprocess.run(['./split',d]+[str(s) for s in starts],stdin=z.stdout,capture_output=True,text=True).stdout.strip(); open(d+'/done','w').write(n)
if not os.path.exists(d+'/done'): split()
total=int(open(d+'/done').read())
r_done=set()
def one(i):
    a=starts[i]; b=starts[i+1] if i+1<len(starts) else total; w='%s/w%s_%06d'%(d,tag,a); cmp='%s/%s%06d.cmp'%(d,tag,a)
    if a==0: st='states/'+name
    else: subprocess.check_call(['python3','restore.py',name,str(a+1),w]); st=w
    env=dict(PATH='/usr/bin:/bin',HOME=os.environ['HOME'],PES_REAL_FROM=str(a),PES_REAL_CLOCK='%s/rec/%s.zst.clock'%(H,name),PES_REAL_REPLAY='%s/rec/%s.zst.replay'%(H,name))
    z=subprocess.Popen(['zstd','-dcf','%s/%06d.zst'%(d,a)],stdout=subprocess.PIPE,stderr=subprocess.DEVNULL)
    env['PES_REAL']='/proc/self/fd/%d'%z.stdout.fileno()
    r=subprocess.run(['nice','-n','8','timeout','900',PROG,st,os.environ['PES21_ROOT']+'/PES2021.exe',os.environ['PES21_ROOT']],stdin=subprocess.DEVNULL,pass_fds=(z.stdout.fileno(),),stdout=subprocess.DEVNULL,stderr=open(cmp,'w'),env=env); z.kill()
    if a: subprocess.call(['rm','-rf',w])
    o=subprocess.run(['python3','parts.py',name,'3',cmp],capture_output=True,text=True).stdout
    return a,b,r.returncode,o
res=list(ThreadPoolExecutor(jobs).map(one,range(len(starts))))
good=0
with open('%s/%sresult.txt'%(d,tag),'w') as f:
    for a,b,c,o in res:
        m=re.search(r'FIRST (\d+)',o); upto=int(re.search(r'up to step (\d+)',o)[1]) if 'up to step' in o else a
        first=int(m[1]) if m else min(upto,b); same=max(0,min(first,b)-a); good+=same
        line='%6d..%6d  same %5d of %5d  exit %d  %s'%(a,b,same,b-a,c,o.strip().replace('\n',' || ')[:700]); print(line,flush=True); f.write(line+'\n')
    line='%s: %d steps, %d the same (%.1f %%), %d pieces'%(name,total,good,100*good/total,len(starts)); print(line); f.write(line+'\n')
