# mccdis.py <rva hex> [bytes before] [bytes after]: disassembles MCC's main program there, naming imports and strings
import sys,struct,re; sys.path.insert(0,'third_party/daisy/pe2mac')
from capstone import *; from capstone.x86 import *
F=open('game/mcc/MCC/Binaries/Win64/MCC-Win64-Shipping.exe','rb').read(); o=struct.unpack_from('<I',F,0x3c)[0]; n=struct.unpack_from('<H',F,o+6)[0]; so=o+24+struct.unpack_from('<H',F,o+20)[0]
S=[struct.unpack_from('<IIII',F,so+40*i+8) for i in range(n)]
def off(r):
    for vs,va,rs,ro in S:
        if va<=r<va+rs: return ro+r-va
D=lambda i: struct.unpack_from('<II',F,o+24+112+8*i)
def cs(r): p=off(r); return F[p:F.index(b'\0',p)].decode('latin1')
imp={}
def thunks(dll,ilt,iat):
    i=0
    while 1:
        v=struct.unpack_from('<Q',F,off(ilt+8*i))[0]
        if not v: break
        imp[iat+8*i]=dll+'!'+('#%d'%(v&0xffff) if v>>63 else cs(v+2)); i+=1
r=D(1)[0]
while 1:
    a=struct.unpack_from('<IIIII',F,off(r))
    if not a[3]: break
    thunks(cs(a[3]),a[0],a[4]); r+=20
r=D(13)[0]
while r:
    a=struct.unpack_from('<IIIIIIII',F,off(r))
    if not a[1]: break
    thunks(cs(a[1]),a[4],a[3]); r+=32
pd,pn=D(3); fn=lambda r: next(((b,e) for b,e,_ in struct.iter_unpack('<III',F[off(pd):off(pd)+pn//12*12]) if b<=r<e),(0,0))
def text(t):
    p=off(t)
    if p is None: return ''
    b=F[p:p+120]; m=re.match(rb'[\x20-\x7e]{4,}',b)
    if m: return repr(m[0].decode())
    m=re.match(rb'(?:[\x20-\x7e]\0){4,}',b); return 'L'+repr(m[0].decode('utf-16le')) if m else ''
if __name__=='__main__':
    R=int(sys.argv[1],16); B=int(sys.argv[2],0) if len(sys.argv)>2 else 0x80; A=int(sys.argv[3],0) if len(sys.argv)>3 else 0x30
    b,e=fn(R); print('function',hex(b),hex(e)); md=Cs(CS_ARCH_X86,CS_MODE_64); md.detail=True
    for i in md.disasm(F[off(b):off(e)],b):
        if R-B<=i.address<=R+A:
            c=''
            for x in i.operands:
                t=i.address+i.size+x.mem.disp if x.type==X86_OP_MEM and x.mem.base==X86_REG_RIP else x.imm if x.type==X86_OP_IMM and i.group(CS_GRP_CALL) else None
                if t: c='; '+hex(t)+' '+(imp.get(t) or text(t))
            print(hex(i.address),i.mnemonic,i.op_str,c)
