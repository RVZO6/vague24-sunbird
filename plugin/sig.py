"""Prints sigs.h. The addresses are of Discord 2.0.101321 for macOS on Apple silicon;
on a newer build, find the four functions again and update them. Needs numpy and capstone."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from da import *
def sig(a,n):
    i=(a-T[2])//4; w=[int(x) for x in code[i:i+n]]; out=[]
    for x in w:
        m=0xffffffff
        if (x&0x7C000000)==0x14000000: m=0xFC000000     # b/bl
        elif (x&0x1F000000)==0x10000000: m=0x9F00001F    # adr/adrp
        out.append((x&m,m))
    return out
def count(s):
    ok=np.ones(len(code)-len(s),bool)
    for k,(v,m) in enumerate(s): ok&=((code[k:k+len(ok)]&np.uint32(m))==v)
    return np.flatnonzero(ok)
for name,a,n in(('MASK',0x1062fb814,48),('SHAPE',0x1062fae14,28),('COVER',0x1062fac3c,26),('BLOB',0x1062fb208,30)):
    s=sig(a,n); h=count(s); print('//',name,len(h),'match',[hex(T[2]+int(x)*4) for x in h][:3],'first 32:',len(count(s[:20])))
    print(f'static const struct ins {name}[] = {{'+','.join('{0x%08x,0x%08x}'%p for p in s)+'};')
