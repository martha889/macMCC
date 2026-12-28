# shot.py <raw RGBA or BGRA frame from W64_SHOT> <out.png> [bgra]: writes it as a PNG at half size; the width is 1728
import sys,zlib,struct
b=open(sys.argv[1],'rb').read(); W=1728; H=len(b)//(W*4); w,h=W//2,H//2; bg=len(sys.argv)>3; rows=[]
for y in range(h):
    r=b[y*2*W*4:(y*2+1)*W*4]; o=bytearray(w*3)
    for c in range(3): o[c::3]=r[(2-c if bg else c)::8]
    rows.append(b'\0'+bytes(o))
k=lambda t,d: struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d))
open(sys.argv[2],'wb').write(b'\x89PNG\r\n\x1a\n'+k(b'IHDR',struct.pack('>IIBBBBB',w,h,8,2,0,0,0))+k(b'IDAT',zlib.compress(b''.join(rows)))+k(b'IEND',b''))
print(W,H)
