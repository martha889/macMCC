"""dllcalls.py <dll> <rva>...: calls and references to a function or address, or (with an imported function's name) to that import."""
import struct,sys,re,bisect,capstone
d=open(sys.argv[1],'rb').read(); o=struct.unpack_from('<I',d,60)[0]; n=struct.unpack_from('<H',d,o+6)[0]; z=struct.unpack_from('<H',d,o+20)[0]
S=[struct.unpack_from('<4I',d,o+24+z+40*i+8) for i in range(n)]
f=lambda r: next((r-v+p for vs,v,rs,p in S if v<=r<v+max(vs,rs)),None)
imp={}
for dd in (1,13):
    r=struct.unpack_from('<I',d,o+24+112+8*dd)[0]
    if not r: continue
    q=f(r)
    while True:
        a=struct.unpack_from('<8I',d,q)
        if dd==1: name,iat,ilt=a[3],a[4],a[0]; q+=20
        else: name,iat,ilt=a[1],a[3],a[4]; q+=32
        if not name: break
        k=0
        while True:
            v=struct.unpack_from('<Q',d,f(ilt)+8*k)[0]
            if not v: break
            if not v>>63: imp[d[f(v)+2:d.index(b'\0',f(v)+2)].decode()]=iat+8*k
            k+=1
pr,ps=struct.unpack_from('<2I',d,o+24+112+24); P=sorted(struct.unpack_from('<2I',d,f(pr)+12*i) for i in range(ps//12)); st=[a for a,_ in P]
vs,va,rs,ro=S[0]; T=d[ro:ro+rs]
for w in sys.argv[2:]:
    t=imp.get(w); t=int(w,16) if t is None else t; print(w,hex(t))
    for pat,pre in ((rb'(?=[\xe8\xe9])',1),(rb'(?=\xff[\x15\x25])',2),(rb'(?=[\x48\x4c][\x8b\x8d][\x05\x0d\x15\x1d\x25\x2d\x35\x3d])',3)):
        for g in re.finditer(pat,T):
            p=g.start()+pre
            if p+4<=len(T) and va+p+4+struct.unpack_from('<i',T,p)[0]==t: a=va+g.start(); i=bisect.bisect(st,a)-1; print('  ',hex(a),{1:'call',2:'call [ ]',3:'ref'}[pre],'in',hex(st[i]))
