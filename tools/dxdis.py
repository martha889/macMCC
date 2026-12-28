"""dxdis.py <shader.dxbc>...: a Direct3D 11 shader's instructions, constant names and inputs."""
import sys,struct; sys.path.insert(0,'third_party/daisy/pe2mac'); import dxbc
N={v:k for k,v in vars(dxbc).items() if k in('TEMP','INPUT','OUTPUT','XTEMP','CB','ICB','RES','SAMP','UAV','TGSM','IMM')}
def names(b):
    n=struct.unpack_from('<I',b,28)[0]
    for o in struct.unpack_from(f'<{n}I',b,32):
        if b[o:o+4]!=b'RDEF': continue
        d=b[o+8:]; s=lambda p:d[p:d.index(0,p)].decode('latin1'); ncb,ocb,nr,ob=struct.unpack_from('<4I',d,0); rd5=d[28:32]==b'RD11'; st=40 if rd5 else 24
        for i in range(nr): q=struct.unpack_from('<8I',d,ob+32*i); print('  bind',s(q[0]),'type',q[1],'dim',q[3],'slot',q[5])
        for i in range(ncb):
            q=struct.unpack_from('<6I',d,ocb+24*i); print('  cbuffer',s(q[0]),'size',q[3])
            for j in range(q[1]): v=struct.unpack_from('<6I',d,q[2]+st*j); (v[3]&2) and print('     +%d c%d.%s %s (%d)'%(v[1],v[1]//16,'xyzw'[v[1]%16//4],s(v[0]),v[2]))
for f in sys.argv[1:]:
    b=open(f,'rb').read(); s=dxbc.Shader(b); print(f,s.kind); names(b)
    print(dxbc.rewrite(b,'f')[0].split('Out f(')[-1])
