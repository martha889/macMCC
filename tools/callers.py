# callers.py <rva hex>...: functions of MCC's main program that call, jump to, or take the address of each address
import sys,struct,re; A=[int(x,16) for x in sys.argv[1:]]; sys.argv=['x']; sys.path.insert(0,'tools')
import mccdis as m
vs,va,rs,ro=m.S[0]; T=m.F[ro:ro+rs]; hit={a:[] for a in A}
for rx,n in ((rb'[\xe8\xe9]',1),(rb'[\x48\x4c]\x8d[\x05\x0d\x15\x1d\x25\x2d\x35\x3d]',3)):
    for g in re.finditer(b'(?='+rx+b')',T):
        p=g.start()+n
        if p+4<=len(T):
            t=va+p+4+struct.unpack_from('<i',T,p)[0]
            if t in hit: hit[t].append(('call' if n==1 else 'lea',hex(va+g.start()),hex(m.fn(va+g.start())[0])))
base=struct.unpack_from('<Q',m.F,m.o+24+24)[0]
for a in A:
    q=struct.pack('<Q',base+a); i=m.F.find(q); d=[]
    while i>=0:
        d+=[hex(v+i-r) for _,v,s,r in m.S if r<=i<r+s]; i=m.F.find(q,i+1)
    print(hex(a),hit[a][:12],'data',d[:8])
