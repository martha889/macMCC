"""lldb script: at the draw whose pixel shader is $TEX_AT, saves its input textures and current target to build/tex (raw, level 0)."""
import lldb, os, sys; sys.path.insert(0,'tools'); import framerec as F
from framerec import rd,ob,nm,q,O,S
BPP={1:16,2:16,9:8,10:8,24:4,26:4,27:4,28:4,29:4,87:4,91:4,34:4,16:8,41:4,61:1}
def hit(fr,loc,d):
    p=fr.thread.process; t=p.target
    if 'C' not in S: S['C']=[s.symbol.addr.GetLoadAddress(t) for s in t.FindSymbols('C') if s.symbol.addr.IsValid()][0]
    if nm(p,q(rd(p,S['C']+O['stage_'],8),0))!=os.environ['TEX_AT']: return F.time.time()-S['t0']>50
    if rd(p,S['C']+O['dst_dsv'],8)!=b'\0'*8: return False   # the full-screen use, not the one in the scene
    a=lambda n:[s.symbol.addr.GetLoadAddress(t) for s in t.FindSymbols(n) if s.symbol.addr.IsValid()][0]
    ev=lambda x:fr.EvaluateExpression(x); r=ev('((void(*)(int))0x%x)(1); 1'%a('flush')); print('flush',r.GetError())
    qa=q(rd(p,a('g_q'),8),0); dv=q(rd(p,a('g_dev'),8),0); b=rd(p,S['C'],O['dst_']); L=[('rt0',ob(p,q(b,O['dst_rtv'])))]+[('t%d'%i,ob(p,q(b,O['stage_']+O['stage_srv']+8*i))) for i in range(16)]
    for n,o in L:
        if not o or o['f'] not in BPP: continue
        tex=q(rd(p,o['res']+O['obj_tex'],8),0); w,h,dd=o['w'],o['h'],max(o['d'],1); rb=(w*BPP[o['f']]+255)&~255; size=rb*h*dd
        e='''typedef struct {unsigned long a,b,c;} S3; id b=((id(*)(id,SEL,unsigned long,unsigned long))objc_msgSend)((id)%d,@selector(newBufferWithLength:options:),%d,0); id c=(id)[(id)%d commandBuffer]; id e=(id)[c blitCommandEncoder]; S3 o={0,0,0}, z={%d,%d,%d};
((void(*)(id,SEL,id,unsigned long,unsigned long,S3,S3,id,unsigned long,unsigned long,unsigned long))objc_msgSend)(e,@selector(copyFromTexture:sourceSlice:sourceLevel:sourceOrigin:sourceSize:toBuffer:destinationOffset:destinationBytesPerRow:destinationBytesPerImage:),(id)%d,0,0,o,z,b,0,%d,%d);
(void)[e endEncoding]; (void)[c commit]; (void)[c waitUntilCompleted]; (unsigned long)[b contents]'''%(dv,size,qa,w,h,dd,tex,rb,rb*h)
        op=lldb.SBExpressionOptions(); op.SetLanguage(lldb.eLanguageTypeObjC_plus_plus); op.SetTimeoutInMicroSeconds(8000000); v=fr.EvaluateExpression('extern "C" void objc_msgSend(void); '+e if 0 else e.replace('objc_msgSend','(void*)0x%x'%a('objc_msgSend')),op)
        if not v.GetError().Success(): print(n,str(v.GetError())[:300]); continue
        fn='build/tex/%s_%s_%dx%dx%d_f%d_r%d.raw'%(os.environ['TEX_AT'][3:9],n,w,h,dd,o['f'],rb); open(fn,'wb').write(rd(p,v.GetValueAsUnsigned(),size)); print(fn)
    return True
def __lldb_init_module(dbg,_):
    for m in ('framerec',): pass
    b=dbg.GetSelectedTarget().BreakpointCreateByName('predraw_'); b.SetScriptCallbackFunction('texdump.hit'); print('at',b.GetNumLocations())
