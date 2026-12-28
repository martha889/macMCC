# sheet.py <out.png> <in.png>...: pictures from shot.py side by side, three across, at half size again
import sys,zlib,struct
def rd(p):
    b=open(p,'rb').read(); w,h=struct.unpack('>II',b[16:24]); i=8; z=b''
    while i<len(b):
        n,=struct.unpack('>I',b[i:i+4]); z+=b[i+8:i+8+n] if b[i+4:i+8]==b'IDAT' else b''; i+=12+n
    d=zlib.decompress(z); s=w*3+1; return w//2,h//2,[b''.join(d[y*2*s+1+x*6:y*2*s+4+x*6] for x in range(w//2)) for y in range(h//2)]
I=[rd(p) for p in sys.argv[2:]]; W=max(i[0] for i in I); H=max(i[1] for i in I); out=[]
for r in range(0,len(I),3):
    for y in range(H): out.append(b'\0'+b''.join((i[2][y] if y<i[1] else b'').ljust(W*3,b'\0') for i in (I[r:r+3]+[(0,0,[])]*3)[:3]))
k=lambda t,d: struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d))
open(sys.argv[1],'wb').write(b'\x89PNG\r\n\x1a\n'+k(b'IHDR',struct.pack('>IIBBBBB',W*3,len(out),8,2,0,0,0))+k(b'IDAT',zlib.compress(b''.join(out)))+k(b'IEND',b''))
