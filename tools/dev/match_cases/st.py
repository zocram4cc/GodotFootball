import struct,bisect
class State:
    def __init__(s,d):
        s.r=[]
        for l in open(d+'/native_maps.txt'):
            p=l.split(); s.r.append((int(p[0],16),int(p[1],16),int(p[2],16)))
        s.r.sort(); s.f=open(d+'/mem.bin','rb'); s.k=[a for a,_,_ in s.r]
    def rd(s,va,n):
        i=bisect.bisect_right(s.k,va)-1; a,z,o=s.r[i]
        assert a<=va<a+z,hex(va)
        s.f.seek(o+va-a); return s.f.read(n)
    def q(s,va): return struct.unpack('<Q',s.rd(va,8))[0]
    def d(s,va): return struct.unpack('<I',s.rd(va,4))[0]
    def b(s,va): return s.rd(va,1)[0]
