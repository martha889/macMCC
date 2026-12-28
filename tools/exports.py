"""exports.py <dll>: its exported functions as ordinal, name, address."""
import struct,sys
d=open(sys.argv[1],'rb').read(); o=struct.unpack_from('<I',d,60)[0]; n=struct.unpack_from('<H',d,o+6)[0]; z=struct.unpack_from('<H',d,o+20)[0]
S=[struct.unpack_from('<4I',d,o+24+z+40*i+8) for i in range(n)]
f=lambda r: next(r-v+p for vs,v,rs,p in S if v<=r<v+max(vs,rs))
e=f(struct.unpack_from('<I',d,o+24+112)[0]); b,nf,nn,af,an,ao=struct.unpack_from('<6I',d,e+16)
nm={struct.unpack_from('<H',d,f(ao)+2*i)[0]:(lambda q:d[q:d.index(b'\0',q)].decode())(f(struct.unpack_from('<I',d,f(an)+4*i)[0])) for i in range(nn)}
for i in range(nf): print(b+i,nm.get(i,'(no name)'),hex(struct.unpack_from('<I',d,f(af)+4*i)[0]))
