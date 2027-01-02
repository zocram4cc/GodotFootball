#!/usr/bin/env python3
"""join.py NAME[:FROM]...: a piece whose start state was kept while another thread of PES's was making room in memory ends at once; here it is compared from the
state before it. So is the one that begins at FROM: in the middle of loading a man who comes on, say"""
import os,re,subprocess,sys
H = os.environ['PES_REAL_WORK']; os.chdir(H); PROG=H+'/pes_match_real'
for name in sys.argv[1:]:
    name,*begins=name.split(':'); begins={int(b) for b in begins}
    d='seg/'+name; L=open(d+'/result.txt').read().rstrip('\n').split('\n'); P=[tuple(map(int,re.match(r'\s*(\d+)\.\.\s*(\d+).*exit (-?\d+)',l).groups())) for l in L[:-1]]; out=[]; i=0
    while i<len(P):
        a,b,x=P[i]
        if i+1<len(P) and (P[i+1][2]!=0 and x==0 or P[i+1][0] in begins):
            b=P[i+1][1]; j='%s/join%06d'%(d,a); os.makedirs(j,exist_ok=True)
            z=subprocess.Popen(['zstd','-dcf','rec/%s.zst'%name],stdout=subprocess.PIPE); subprocess.run(['./split',j,str(a),str(b)],stdin=z.stdout,stdout=subprocess.DEVNULL); z.wait()
            st='states/'+name if a==0 else j+'/w'
            if a: subprocess.check_call(['python3','restore.py',name,str(a+1),st])
            z=subprocess.Popen(['zstd','-dcf','%s/%06d.zst'%(j,a)],stdout=subprocess.PIPE,stderr=subprocess.DEVNULL); cmp='%s/%06d.cmp'%(d,a)
            env=dict(PATH='/usr/bin:/bin',HOME=os.environ['HOME'],PES_REAL_FROM=str(a),PES_REAL_CLOCK='%s/rec/%s.zst.clock'%(H,name),PES_REAL_REPLAY='%s/rec/%s.zst.replay'%(H,name),PES_REAL='/proc/self/fd/%d'%z.stdout.fileno())
            r=subprocess.run(['nice','-n','8','timeout','900',PROG,st,os.environ['PES21_ROOT']+'/PES2021.exe',os.environ['PES21_ROOT']],stdin=subprocess.DEVNULL,pass_fds=(z.stdout.fileno(),),stdout=subprocess.DEVNULL,stderr=open(cmp,'w'),env=env); z.kill(); subprocess.call(['rm','-rf',j])
            o=subprocess.run(['python3','parts.py',name,'3',cmp],capture_output=True,text=True).stdout; m=re.search(r'FIRST (\d+)',o); up=int(re.search(r'up to step (\d+)',o)[1]); first=int(m[1]) if m else min(up,b)
            out.append((a,b,r.returncode,max(0,min(first,b)-a),o.strip().replace('\n',' || ')[:700])); i+=2
        else: m=re.search(r'same\s+(\d+)',L[i]); out.append((a,b,x,int(m[1]),L[i].split('exit %d  '%x,1)[1])); i+=1
    good=sum(o[3] for o in out); total=out[-1][1]
    with open(d+'/result.txt','w') as f:
        for a,b,x,s,o in out: f.write('%6d..%6d  same %5d of %5d  exit %d  %s\n'%(a,b,s,b-a,x,o))
        l='%s: %d steps, %d the same (%.1f %%), %d pieces'%(name,total,good,100*good/total,len(out)); f.write(l+'\n'); print(l,flush=True)
