# savefoul.py OUT RUN FRAME NAME [PROGRAM]: plays run RUN of a soak again and saves the state after FRAME as states/NAME
import os, sys
sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__)); SCRATCH = os.environ['GF_SCRATCH']
sys.path[:0] = [HERE, os.path.dirname(HERE)]
import json,os,subprocess,sys,time,shutil
import soak,random
S=SCRATCH; out,run,frame,name=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),sys.argv[4]; prog=S+'/prog/'+(sys.argv[5] if len(sys.argv)>5 else 'rel26')
r=[x for x in soak.read(out+'/results.jsonl') if x['run']==run][-1]; state=os.environ['GF_START_STATE']
first=next(int(l.split()[1],16) for l in open(state+'/start.txt') if l.startswith('frame '))
rng=random.Random('%d %d'%(r['of_seed'],run)); teams={int(l.split('\t')[0]) for l in subprocess.run([prog,state,os.environ['PES21_ROOT']+'/PES2021.exe','--teams'],capture_output=True,text=True,errors='replace').stdout.splitlines() if l.split('\t')[0].isdigit() and int(l.split('\t')[0])}
assert rng.sample(sorted(teams),2)==[r['home'],r['away']]; assert rng.randrange(1<<31)==r['seed']
d=S+'/states/'+name; orders=d+'.orders'; open(orders,'w').writelines('%d %s\n'%l for l in soak.orders(rng,first))
c=[prog,state,os.environ['PES21_ROOT']+'/PES2021.exe',os.environ['PES21_ROOT'],'--home',str(r['home']),'--away',str(r['away']),'--seed',str(r['seed']),'--one-match']
for k,v in r['settings'].items(): c+=['--'+k,str(v)]
e=open(d+'.err','w+'); p=subprocess.Popen(['nice','-n','19']+c,stdout=subprocess.DEVNULL,stderr=e,stdin=subprocess.DEVNULL,env={**os.environ,'PES_COACH_PLAY':orders,'PES_SAVE':'%d %s'%(frame,d)})
t=time.time()
while p.poll() is None and time.time()-t<400 and 'saved to' not in open(d+'.err').read(): time.sleep(1)
p.kill(); print([l.strip()[:160] for l in open(d+'.err') if 'saved to' in l or 'untrans' in l],'%.0f s'%(time.time()-t))
