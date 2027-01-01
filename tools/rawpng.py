"""rawpng.py <name_WxHxD_fN_rROW.raw>...: saved textures -> PNG beside them, with each channel's range."""
import sys,re,struct,zlib
def h2f(h):
    s,e,f=h>>15,h>>10&31,h&1023; v=f/2**24 if e==0 else (float('inf') if f==0 else float('nan')) if e==31 else (1+f/1024)*2.0**(e-15); return -v if s else v
for fn in sys.argv[1:]:
    w,h,d,f,r=map(int,re.search(r'_(\d+)x(\d+)x(\d+)_f(\d+)_r(\d+)',fn).groups()); b=open(fn,'rb').read(); rows=[]; ch=[[],[],[],[]]
    for z in range(d):
        for y in range(h):
            q=b[(z*h+y)*r:(z*h+y)*r+w*(8 if f==10 else 4)]
            if f==10:
                v=[h2f(x) for x in struct.unpack('<%dH'%(4*w),q)]
                for c in range(4): ch[c]+=v[c::4]
                q=bytes(0 if x!=x else max(0,min(255,int(max(x,0)**.4545*255))) if x<1e9 else 255 for x in v)
            elif f==26:
                v=[(1+(m&(1<<b)-1)/(1<<b))*2.0**((m>>b)-15) if m>>b else m/(1<<b)*2.0**-14 for p in struct.unpack('<%dI'%w,q) for m,b in ((p&2047,6),(p>>11&2047,6),(p>>22,5),(0,5))]
                for c in range(4): ch[c]+=v[c::4]
                q=bytes(min(255,int(x**.4545*255)) for x in v)
            else:
                if f==87: q=bytes(q[i+k] for i in range(0,4*w,4) for k in (2,1,0,3))
                if y%4==0 or d>1:
                    for c in range(4): ch[c]+=list(q[c::4])
            rows.append(b'\0'+bytes(x for i in range(0,4*w,4) for x in q[i:i+3]))
    print(fn.split('/')[-1],' '.join('%s %.4g..%.4g avg %.4g'%('rgba'[c],min(x),max(x),sum(x)/len(x)) for c,x in enumerate(ch)))
    k=lambda t,x:struct.pack('>I',len(x))+t+x+struct.pack('>I',zlib.crc32(t+x)); open(fn[:-3]+'png','wb').write(b'\x89PNG\r\n\x1a\n'+k(b'IHDR',struct.pack('>IIBBBBB',w,h*d,8,2,0,0,0))+k(b'IDAT',zlib.compress(b''.join(rows),1))+k(b'IEND',b''))
