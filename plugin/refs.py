import numpy as np,struct,sys,pickle,os
B=os.path.expanduser("~/Library/Application Support/Sunbird/Sunbird.app/Contents/MacOS/Discord")
d=np.memmap(B,dtype=np.uint8,mode='r')
# parse segments
h=bytes(d[:32]);ncmds=struct.unpack('<I',h[16:20])[0];o=32;secs=[]
for _ in range(ncmds):
    c,s=struct.unpack('<II',bytes(d[o:o+8]))
    if c==0x19:
        ns=struct.unpack('<I',bytes(d[o+64:o+68]))[0];p=o+72
        for i in range(ns):
            n=bytes(d[p:p+16]).rstrip(b'\0').decode();seg=bytes(d[p+16:p+32]).rstrip(b'\0').decode();a,sz,off=struct.unpack('<QQI',bytes(d[p+32:p+52]));secs.append((seg,n,a,sz,off));p+=80
    o+=s
def v2o(v):
    for seg,n,a,sz,off in secs:
        if a<=v<a+sz and off: return off+v-a
def find(b,sect=None):
    raw=bytes(d) if False else None
    out=[]
    for seg,n,a,sz,off in secs:
        if n in('__const','__cstring','__data') and off:
            m=bytes(d[off:off+sz]);i=m.find(b)
            while i>=0: out.append(a+i);i=m.find(b,i+1)
    return out
T=next(s for s in secs if s[1]=='__text')
code=np.frombuffer(bytes(d[T[4]:T[4]+T[3]//4*4]),dtype='<u4')
def xref(targets):
    """adrp+add / adr refs to exact addresses in targets(dict)"""
    pc=T[2]+np.arange(len(code),dtype=np.int64)*4
    isadrp=(code&0x9F000000)==0x90000000
    idx=np.flatnonzero(isadrp); w=code[idx].astype(np.int64)
    imm=((w>>29)&3)|(((w>>5)&0x7FFFF)<<2); imm=np.where(imm&(1<<20),imm-(1<<21),imm); page=((pc[idx]>>12)+imm)<<12; rd=w&31
    out={}
    pages={}
    for t in targets: pages.setdefault(t&~0xfff,[]).append(t)
    for pg,ts in pages.items():
        for k in idx[page==pg]:
            r=int(code[k]&31)
            for j in range(1,9):
                x=int(code[k+j])
                if (x&0xFFC00000)==0x91000000 and ((x>>5)&31)==r:
                    t=pg+((x>>10)&0xfff)
                    if t in targets: out.setdefault(t,[]).append(int(pc[k]))
                    break
    return out
def locs(path):
    """core::panic::Location records whose file ends with path"""
    res={}
    for s in find(path):
        # find start of string: preceded by other string; Location ptr is the full path start
        off=v2o(s); k=off
        full=bytes(d[off-200:off]); st=full.rfind(b'external/'); base=s-200+st if st>=0 else s; ln=s+len(path)-base
        tgt=base-0x100000000
        for seg,n,a,sz,o in secs:
            if n in('__const','__data') and o and seg!='__TEXT':
                q=np.frombuffer(bytes(d[o:o+sz//8*8]),dtype='<u8'); hit=np.flatnonzero(((q&0xFFFFFFFFF)==tgt)|((q&0xFFFFFFFFF)==base&0xFFFFFFFFF))
                for i in hit:
                    if i+2<len(q) and int(q[i+1])==ln: res[a+int(i)*8]=(int(q[i+2])&0xffffffff,int(q[i+2])>>32)
    return res
if __name__=='__main__':
    for p in sys.argv[1:]:
        L=locs(p.encode()); X=xref(L); print('==',p,len(L),'locations')
        for a,(l,c) in sorted(L.items(),key=lambda x:x[1]): print(f'  {l}:{c}',[hex(x) for x in X.get(a,[])][:6])
