import sys
n,k,o=sys.argv[1],sys.argv[2],int(sys.argv[3],16)
S=sorted((int(v,16),int(x,16)) for x,v in (l.split() for l in open('rec/%s.zst.slots'%n)))
D={'info':0x270,'ball':0x40}
for i in range(2): D['team%d'%i]=0x1928+i*0x28
for i in range(26): D['body%d'%i]=0x1dd8+i*0x28; D['card%d'%i]=0x19c8+i*0x28
print('%x'%(next(v for v,x in S if x==D[k])+o))
