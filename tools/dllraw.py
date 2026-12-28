# dllraw.py <file> <rva hex> <end rva hex> | fn <rva hex>: plain disassembly of a library, naming strings and imports
import sys,re,struct,capstone; sys.path.insert(0,'third_party/daisy'); from pe2mac import pe64
pe=pe64.PE64(sys.argv[1]); img=bytes(pe.img); c=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_64)
P=sorted(struct.unpack_from('<II',img,pe.dirs[3][0]+12*k) for k in range(pe.dirs[3][1]//12))
def fn(a): return next(((b,e) for b,e in P if b<=a<e),(a,a+64))
a,b=(fn(int(sys.argv[3],16)) if sys.argv[2]=='fn' else (int(sys.argv[2],16),int(sys.argv[3],16)))
imp={}
r=pe.dirs[1][0]
while r and struct.unpack_from('<I',img,r+12)[0]:
    o,_,_,n,f=struct.unpack_from('<IIIII',img,r); d=img[n:img.index(b'\0',n)].decode(); k=0
    while (v:=struct.unpack_from('<Q',img,(o or f)+8*k)[0]): imp[f+8*k]=d+'!'+(f'#{v&65535}' if v>>63 else img[v+2:img.index(b'\0',v+2)].decode()); k+=1
    r+=20
def s(t):
    if t in imp: return imp[t]
    if not 0<=t<len(img): return ''
    z=img[t:t+90].split(b'\0')[0]
    if len(z)>3 and all(32<=x<127 for x in z): return ascii(z.decode())
    w=img[t:t+120].decode('utf-16le','replace').split('\0')[0]
    return 'L'+ascii(w) if len(w)>3 and w.isascii() and w.isprintable() else ''
print(f'function {fn(a)[0]:#x}-{fn(a)[1]:#x}')
for i in c.disasm(img[a:b],a):
    g=re.search(r'\[rip ([+-]) (0x[0-9a-f]+)\]',i.op_str); t=(i.address+i.size+(1 if g[1]=='+' else -1)*int(g[2],16)) if g else None
    print(hex(i.address),i.mnemonic,i.op_str.replace('ptr ',''),(f'; {t:#x} {s(t)}' if t else ''))
