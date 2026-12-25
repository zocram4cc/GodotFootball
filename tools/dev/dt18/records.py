# records.py: the named records of a constant_*.bin (WESYS header, zlib, {offset,size,name} table)
import struct,zlib,sys,os
H=os.path.dirname(os.path.abspath(__file__))
def recs(path):
    b=open(path,'rb').read(); i=b.find(b'WESYS'); f=zlib.decompress(b[16:]) if i>=0 else b
    n,t=struct.unpack_from('<II',f); o={}
    for k in range(n):
        a,s,q=struct.unpack_from('<III',f,t+12*k); o[f[q:f.index(b'\0',q)].decode()]=f[a:a+s]
    return o
