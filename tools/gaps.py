# gaps.py <file>...: code whose unwind entry stops short: the function's last listed instruction does not end it, so the converter must go on past the entry's end
import sys,struct,capstone
sys.path.insert(0,'third_party/daisy'); from pe2mac import pe64
c=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_64)
for path in sys.argv[1:]:
    pe=pe64.PE64(path); r,z=pe.dirs[3]; img=bytes(pe.img); F=sorted(struct.unpack_from('<II',img,r+12*k) for k in range(z//12)); st={b for b,_ in F}; bad=[]
    for b,e in F:
        if e in st or e<=b or img[e] in (0xcc,): continue
        last=None
        for i in c.disasm(img[b:e],b): last=i
        if last is None or last.address+last.size!=e: continue
        m=last.mnemonic.split()[-1]
        if m in ('ret','jmp','int3','ud2','call','hlt'): continue
        n=next(c.disasm(img[e:e+16],e),None); bad.append((hex(b),hex(e),last.mnemonic+' '+last.op_str,'->',n and n.mnemonic+' '+n.op_str))
    print(path.split('/')[-1],len(F),'functions,',len(bad),'cut short'); [print('  ',*x) for x in bad[:12]]
