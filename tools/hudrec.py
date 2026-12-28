"""lldb script: arguments, vertices and constants of the HUD draws after the smoothing step. Ends by itself after 45 s."""
import sys,struct,os; sys.path.insert(0,'tools'); import framerec as F
from framerec import rd,ob,nm,q,O,S
K=dict(k=0); late=lambda:F.time.time()-S['t0']>45
def tick(fr,loc,d): return late()
def hit(fr,loc,d):
    p=fr.thread.process; t=p.target
    if 'C' not in S: S['C']=[s.symbol.addr.GetLoadAddress(t) for s in t.FindSymbols('C') if s.symbol.addr.IsValid()][0]
    n=nm(p,q(rd(p,S['C']+O['stage_'],8),0))
    if not K['k']:
        if n!='ps_7f6d2593c9f23851': return late()
        K['k']=1; return False
    K['k']+=1; k=K['k']; w=S['out']; b=rd(p,S['C'],O['dst_']); u=lambda o,f='<I':struct.unpack_from(f,b,o); f1=fr.thread.GetFrameAtIndex(1)
    vb=ob(p,q(b,O['dst_vb'])); st,of=u(O['dst_vbs'])[0],u(O['dst_vbo'])[0]
    w.write('%d %s from %s regs %s topo %d stride %d off %d nsc %d sc %s vb %x size %d\n'%(k,n[3:9],f1.GetFunctionName(),[f1.FindRegister('x%d'%i).GetValueAsUnsigned()&0xffffffff for i in range(19,25)],u(O['dst_topo'])[0],st,of,u(O['dst_nsc'])[0],u(O['dst_sc'],'<4i'),vb['buf']&0xffffff if vb else 0,vb['size'] if vb else 0))
    if k in (3,4,5,40,290,400,598):
        a=lambda c:fr.EvaluateExpression('(unsigned long)[(id)0x%x contents]'%c['buf']).GetValueAsUnsigned()
        if vb and st: m=rd(p,a(vb)+of,st*8); [w.write('   v%d %s\n'%(j,' '.join('%.5g'%x for x in struct.unpack_from('<%df'%(st//4),m,st*j)))) for j in range(8)]
        for s,nme in ((0,'vs'),(1,'ps')):
            for i in range(3):
                c=ob(p,q(b,s*O['stage_']+O['stage_cb']+8*i))
                if c and c['buf']: m=rd(p,a(c),min(c['size'],256)); w.write('   %s cb%d size %d\n'%(nme,i,c['size'])+''.join('      c%d %s\n'%(j,' '.join('%.5g'%x for x in struct.unpack_from('<4f',m,16*j))) for j in range(len(m)//16)))
    w.flush(); return k>=634 or late()
def __lldb_init_module(dbg,_):
    for n,f in (('predraw_','hit'),('w_IDXGISwapChain_Present','tick')): b=dbg.GetSelectedTarget().BreakpointCreateByName(n); b.SetScriptCallbackFunction('hudrec.'+f)
