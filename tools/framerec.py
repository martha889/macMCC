"""lldb script: records one drawn frame of a running game (every draw's shaders and targets, and the constants of the
pixel shaders named in $FRAME_CB). Output: $FRAME_OUT. Offsets come from $FRAME_OFF (made by tests of the obj struct)."""
import lldb, os, struct, time
O=dict((l.split('=')[0],int(l.split('=')[1])) for l in open(os.environ['FRAME_OFF']).read().split() if '=' in l); W=os.environ.get('FRAME_CB','').split(',')
S=dict(n=0,frames=0,out=open(os.environ['FRAME_OUT'],'w'),t0=time.time(),names={},done=0)
def rd(p,a,n):
    e=lldb.SBError(); b=p.ReadMemory(a,n,e); return b if e.Success() else b'\0'*n
def q(b,o): return struct.unpack_from('<Q',b,o)[0]
def ob(p,a):
    if not a: return None
    b=rd(p,a,140); v=struct.unpack('<I',rd(p,a+O['obj_vfmt'],4))[0]; r=q(b,O['obj_res']); rb=rd(p,r,140) if r else b
    w,h,d,m,_,f,s=struct.unpack_from('<7I',rb,O['obj_w']); return dict(a=a,res=r,vf=v,w=w,h=h,d=d,m=m,f=f,s=s,size=struct.unpack_from('<I',b,O['obj_size'])[0],buf=q(b,O['obj_buf']))
def nm(p,a):
    if not a: return '-'
    if a not in S['names']: S['names'][a]=rd(p,a+O['obj_name'],64).split(b'\0')[0].decode('latin1')
    return S['names'][a]
def tx(o): return '%x:%dx%d%s f%d/v%d'%(o['res']&0xffffff,o['w'],o['h'],'x%d'%o['d'] if o['d']>1 else '',o['f'],o['vf']) if o else '-'
def draw(fr,loc,d):
    p=fr.thread.process; t=p.target
    if 'C' not in S: S['C']=[s.symbol.addr.GetLoadAddress(t) for s in t.FindSymbols('C') if s.symbol.addr.IsValid()][0]
    if not S['frames'] and not os.environ.get('FRAME_FROM'): return time.time()-S['t0']>50
    if os.environ.get('FRAME_FROM') and not S.get('on'):   # quiet until this pixel shader draws
        if nm(p,q(rd(p,S['C']+O['stage_'],8),0))!=os.environ['FRAME_FROM']: return time.time()-S['t0']>50
        S['on']=1; S['frames']=1
    if rd(p,S['C']+O['dst_dsv'],8)!=b'\0'*8 and nm(p,q(rd(p,S['C']+O['stage_'],8),0)) not in W: S['n']+=1; return time.time()-S['t0']>50   # scene draws: counted only
    b=rd(p,S['C'],O['dst_']); st=O['stage_']; vs,ps=nm(p,q(b,0)),nm(p,q(b,st)); rt=[ob(p,q(b,O['dst_rtv']+8*i)) for i in range(4)]
    S['n']+=1; full=ps in W or W==['all']; sr=[(i,ob(p,q(b,st+O['stage_srv']+8*i))) for i in range(20)] if full or (rt[0] and not q(b,O['dst_dsv'])) else []
    bl=q(b,O['dst_blend']); bs=struct.unpack('<8I',rd(p,bl+O['obj_st'],32)) if bl else ()
    S['out'].write('%d %s %s rt %s ds %d blend %s | %s\n'%(S['n'],vs,ps,' ; '.join(tx(o) for o in rt if o),bool(q(b,O['dst_dsv'])),bs[2:] if len(bs)>2 and bs[2] else '-',' '.join('t%d=%s'%(i,tx(o)) for i,o in sr if o)))
    if full:
        for i in range(8):
            c=ob(p,q(b,st+O['stage_cb']+8*i))
            if c and c['buf']:
                off=struct.unpack_from('<I',b,st+O['stage_cbo']+4*i)[0]; v=fr.EvaluateExpression('(unsigned long)[(id)0x%x contents]'%c['buf']); n=min(c['size'],1024); m=rd(p,v.GetValueAsUnsigned()+off*0,n)
                S['out'].write('   cb%d size %d off %d\n'%(i,c['size'],off)+''.join('      c%d %s\n'%(k,' '.join('%.5g'%x for x in struct.unpack_from('<4f',m,16*k))) for k in range(min(n//16,24))))
    S['out'].flush(); return time.time()-S['t0']>50
def present(fr,loc,d):
    if os.environ.get('FRAME_FROM') and not S.get('on'): return False
    S['frames']+=1; S['out'].write('present\n'); S['out'].flush(); return S['frames']>=2 and (S['n']>50 or S.get('on')) or time.time()-S['t0']>50
def __lldb_init_module(dbg,_):
    t=dbg.GetSelectedTarget()
    for n,f in ((os.environ.get('FRAME_AT','predraw_'),'draw'),('w_IDXGISwapChain_Present','present')): b=t.BreakpointCreateByName(n); b.SetScriptCallbackFunction('framerec.'+f); print(n,b.GetNumLocations())
