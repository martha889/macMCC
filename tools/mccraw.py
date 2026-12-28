# mccraw.py <rva hex> <end rva hex>: plain disassembly of MCC's main program, with what each address holds
import sys,re,struct; a,b=[int(x,16) for x in sys.argv[1:3]]; sys.argv=['x']; sys.path.insert(0,'tools')
import mccdis as m, capstone
vs,va,rs,ro=m.S[0]; c=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_64)
def s(t):
    for v,x,r,o in m.S:
        if x<=t<x+r:
            d=m.F[o+t-x:o+t-x+80]; z=d.split(b'\0')[0]
            if len(z)>3 and z.isascii(): return ascii(z.decode())
            w=d[:len(d)//2*2].decode('utf-16le','replace').split('\0')[0]
            if len(w)>3 and w.isascii(): return 'L'+ascii(w)
    return ''
for i in c.disasm(m.F[ro+a-va:ro+b-va],a):
    g=re.search(r'\[rip ([+-]) (0x[0-9a-f]+)\]',i.op_str); t=(i.address+i.size+(1 if g[1]=='+' else -1)*int(g[2],16)) if g else None
    print(hex(i.address),i.mnemonic,i.op_str.replace('ptr ',''),(f'; {t:#x} {s(t)}' if t else ''))
