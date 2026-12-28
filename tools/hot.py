"""hot.py <sample output>: for each busy thread, its busy share and the functions where the time goes (self time and time below named calls)."""
import re,sys,collections
idle=re.compile(r'__psynch|semaphore_|mach_msg|kevent|__ulock_wait|__select|usleep|__semwait|__workq_kernreturn|poll|nanosleep|swtch|recvfrom|__read_nocancel|start_wqthread')
L=open(sys.argv[1],errors='replace').read().split('Call graph:')[1].split('Total number in stack')[0].split('\n'); th=[]; cur=None
for l in L:
    m=re.match(r'^    (\d+) (Thread_.*)',l)
    if m: cur=[int(m[1]),m[2][:60],[]]; th.append(cur); continue
    m=re.match(r'^([ +!:|]*)(\d+) (.*)',l)
    if m and cur: cur[2].append((len(m[1]),int(m[2]),re.sub(r'\s+\(in ([^)]*)\).*',r' [\1]',m[3])))
out=[]
for n,name,rows in th:
    selfs=collections.Counter(); inc=collections.Counter(); st=[]
    for i,(d,c,f) in enumerate(rows):
        while st and st[-1][0]>=d: st.pop()
        kids=0
        for d2,c2,_ in rows[i+1:]:
            if d2<=d: break
            if d2==min((x[0] for x in rows[i+1:i+2]),default=0): kids+=c2
        s=c-kids
        if s>0: selfs[f]+=s
        if f not in [x[1] for x in st]: inc[f]+=c
        st.append((d,f))
    busy=sum(v for k,v in selfs.items() if not idle.search(k)); out.append((busy,n,name,selfs,inc))
out.sort(key=lambda x:-x[0])
for busy,n,name,selfs,inc in out[:int(sys.argv[2]) if len(sys.argv)>2 else 5]:
    print(f'== {name}: busy {100*busy//max(n,1)}% of {n}'); print('  self:'); [print(f'   {100*v/n:5.1f}% {k[:100]}') for k,v in selfs.most_common(22)]; print('  under:'); [print(f'   {100*v/n:5.1f}% {k[:100]}') for k,v in inc.most_common(200) if re.search(r'w_ID3D|w_IDXGI|predraw|pso|bindstage|flush|renc|upload|copysub|made_shader|need|d11|readwait|w_kernel|w_ntdll|w_user|a64_',k)][:26]
