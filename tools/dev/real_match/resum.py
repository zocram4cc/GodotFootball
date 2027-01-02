"""resum.py NAME...: the sums of matches already compared, by the rules of parts.py as they stand"""
import re,subprocess,sys,os
for n in sys.argv[1:]:
    good=total=0; out=[]
    for l in open('seg/%s/result.txt'%n):
        m=re.match(r'\s*(\d+)\.\.\s*(\d+).*exit (\d+)',l)
        if not m: continue
        a,b,x=map(int,m.groups()); o=subprocess.run(['python3','parts.py',n,'2','seg/%s/%06d.cmp'%(n,a)],capture_output=True,text=True); t=o.stdout
        f=re.search(r'FIRST (\d+)',t); u=int(re.search(r'up to step (\d+)',t)[1]); first=int(f[1]) if f else min(u,b); same=max(0,min(first,b)-a); good+=same; total+=b-a
        if same<b-a: out.append('   %d..%d same %d, %d not%s %s'%(a,b,same,b-a-same,' (ours ended)' if x else '',' || '.join(t.strip().split('\n')[1:3])[:150]))
    print('%s: %d of %d steps the same, %.2f %%'%(n,good,total,100*good/total)); print('\n'.join(out))
