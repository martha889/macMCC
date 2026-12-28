"""lldb script: what happens between Halo's last HUD draw and its picture reaching the window: dispatches, copies, draws. Ends after 45 s."""
import sys,struct,os; sys.path.insert(0,'tools'); import framerec as F
from framerec import rd,ob,nm,q,O,S,tx
K=dict(on=0,pr=0); late=lambda:F.time.time()-S['t0']>45
def base(fr):
    p=fr.thread.process; t=p.target
    if 'C' not in S: S['C']=[s.symbol.addr.GetLoadAddress(t) for s in t.FindSymbols('C') if s.symbol.addr.IsValid()][0]
    return p,rd(p,S['C'],O['dst_'])
def cbs(fr,p,b,s):
    for i in range(4):
        c=ob(p,q(b,s*O['stage_']+O['stage_cb']+8*i))
        if c and c['buf']: v=fr.EvaluateExpression('(unsigned long)[(id)0x%x contents]'%c['buf']).GetValueAsUnsigned(); m=rd(p,v,min(c['size'],192)); S['out'].write('   cb%d size %d\n'%(i,c['size'])+''.join('      c%d %s\n'%(j,' '.join('%.5g'%x for x in struct.unpack_from('<4f',m,16*j))) for j in range(len(m)//16)))
def draw(fr,loc,d):
    p=fr.thread.process
    if 'C' not in S: base(fr)
    n=nm(p,q(rd(p,S['C']+O['stage_'],8),0))
    if n=='ps_7f6d2593c9f23851': K['on']=1
    if not K['on'] or n in ('ps_d1202e371e0656d7','ps_4f902e1bb967a04b','ps_7f6d2593c9f23851'): return late()
    p,b=base(fr); st=O['stage_']; S['out'].write('draw %s rt %s | %s\n'%(n,tx(ob(p,q(b,O['dst_rtv']))),' '.join('t%d=%s'%(i,tx(ob(p,q(b,st+O['stage_srv']+8*i)))) for i in range(4)))); S['out'].flush(); return late()
def disp(fr,loc,d):
    if not K['on']: return late()
    p,b=base(fr); s=2*O['stage_']; n=nm(p,q(b,s)); S['out'].write('dispatch %s %s | %s | uav %s\n'%(n,[fr.FindRegister('x%d'%i).GetValueAsUnsigned()&0xffffffff for i in range(4)],' '.join('t%d=%s'%(i,tx(ob(p,q(b,s+O['stage_srv']+8*i)))) for i in range(4)),[tx(ob(p,q(b,O['dst_uav']+8*i))) for i in range(2)])); cbs(fr,p,b,2); S['out'].flush(); return late()
def copy(fr,loc,d):
    if not K['on']: return late()
    p,b=base(fr); r=[fr.FindRegister('x%d'%i).GetValueAsUnsigned() for i in range(6)]; S['out'].write('%s %s\n'%(fr.GetFunctionName(),[tx(dict(ob(p,x),res=x)) for x in r[:6] if x>0x100000000])); S['out'].flush(); return late()
def pres(fr,loc,d):
    if K['on']: K['pr']+=1; S['out'].write('present\n')
    return K['pr']>=2 or late()
def __lldb_init_module(dbg,_):
    for n,f in (('predraw_','draw'),('w_ID3D11DeviceContext_Dispatch','disp'),('disp','disp'),('w_ID3D11DeviceContext_CopyResource','copy'),('w_ID3D11DeviceContext_ResolveSubresource','copy'),('copysub','copy'),('w_IDXGISwapChain_Present','pres')): b=dbg.GetSelectedTarget().BreakpointCreateByName(n); b.SetScriptCallbackFunction('endrec.'+f); print('at',n,b.GetNumLocations())
