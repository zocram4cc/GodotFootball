# registry.py: the constant registry's table {json path, factory} in the image
import image as im
def cs(p):
    if not im.IB<p<im.IB+len(im.I): return None
    b=im.rd(p,160).split(b'\0')[0]
    try: return b.decode('ascii')
    except: return None
REG=0x142b49810-16*183
def table():
    o=[]
    i=0
    while True:
        a=REG+16*i; n=cs(im.u64(a)); 
        if not n: break
        o.append((i,n,im.u64(a+8))); i+=1
    return o
if __name__=='__main__':
    for r in table(): print(r[0],r[1].replace('DevelopData/common/match/constant/',''),hex(r[2]))
