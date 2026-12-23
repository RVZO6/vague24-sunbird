import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from refs import *
from capstone import Cs,CS_ARCH_ARM64,CS_MODE_ARM
M=Cs(CS_ARCH_ARM64,CS_MODE_ARM)
def fstart(v):
    # back to a prologue: sub sp / stp x..,[sp,#-..]! following ret/b/brk
    i=(v-T[2])//4
    while i>0:
        p=int(code[i-1]); c=int(code[i])
        if (p==0xd65f03c0 or (p&0xFC000000)==0x14000000 or (p&0xFFE0001F)==0xD4200000 or (p&0xFC000000)==0x94000000) and ((c&0xFF8003FF)==0xD10003FF or (c&0xFFC07FFF|0)==0xA9807BFD or (c&0xFFC003E0)==0xA98003E0 or (c&0xFFC003E0)==0x6D8003E0): return T[2]+i*4
        i-=1
def dis(a,n):
    o=v2o(a); return [(x.address,x.mnemonic,x.op_str) for x in M.disasm(bytes(d[o:o+n*4]),a)]
if __name__=='__main__':
    a=int(sys.argv[1],16); n=int(sys.argv[2]); a=fstart(a) if len(sys.argv)>3 else a; print('start',hex(a))
    for x in dis(a,n): print('%x %s %s'%x)
