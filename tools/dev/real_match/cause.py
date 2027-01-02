"""cause.py NAME...: for each piece that parts, did the player of films (slot 1f8) part before the match did, and by what"""
import re,sys,bisect,os
H = os.environ['PES_REAL_WORK']
T={'n':0}
for n in sys.argv[1:]:
    S=[(int(v,16),int(o,16)) for o,v in (l.split() for l in open('%s/rec/%s.zst.slots'%(H,n)))]; V=sorted({v for v,_ in S}); base=next(v for v,o in S if o==0x1f8); end=V[V.index(base)+1]
    for l in open('%s/seg/%s/result.txt'%(H,n)):
        m=re.match(r'\s*(\d+)\.\.\s*(\d+).*FIRST (\d+)',l)
        if not m: continue
        a,b,f=map(int,m.groups()); film=None; what=''
        for x in open('%s/seg/%s/%06d.cmp'%(H,n,a),errors='replace'):
            k=re.match(r'real: step (\d+): (\w+) ours (\w+) theirs (\w+)',x)
            if k and base<=int(k[2],16)<end:
                if int(k[1])>f: break
                o=int(k[2],16)-base
                if film is None: film=int(k[1])
                if int(k[1])==film and len(what)<90: what+=' %x:%s/%s'%(o,k[3],k[4])
            elif k and int(k[1])>f: break
        first=re.search(r'step %d \d+ ([^|]*)'%f,l); print('%s %6d..%6d parts at %6d  film %-22s %s | %s'%(n,a,b,f,'%d (%d before)'%(film,f-film) if film else 'NO',(first[1][:60] if first else ''),what[:90]))
