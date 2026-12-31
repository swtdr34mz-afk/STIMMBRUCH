import json,subprocess,sys,numpy as np; from concurrent.futures import ThreadPoolExecutor
rel=lambda k:(k+9)%12+12 if k<12 else (k-12+3)%12
same=lambda a,b:a==b or a==rel(b)
def score(exe,name):
    M=json.load(open(name+'/meta.json')); N=len(M); h=[list(range(0,N,2)),list(range(1,N,2))]
    with ThreadPoolExecutor(2) as p: outs=list(p.map(lambda ix:subprocess.run([exe]+[f'{name}/{i}.f32' for i in ix],capture_output=True,text=True).stdout.strip().split('\n'),h))
    R={}
    for ix,o in zip(h,outs):
        for j,i in enumerate(ix): R[i]=(list(map(int,o[2*j].split()[1:])),list(map(int,o[2*j+1].split()[1:])))
    first,late,end,exact,leaps,mp,off,live=[],[],[],[],[],[],[],[]; dt=19*256/44100
    for i,m in enumerate(M):
        L,S=R[i]; tr=m['tr']; e=[t for t,_,_ in tr[1:]]+[m['T']]
        for j,((t0,k,b0),t1) in enumerate(zip(tr,e)):
            g=L[int(np.ceil(t0/dt)):int(t1/dt)]; ok=np.array([same(q,k) for q in g]); end.append(ok[-1]); exact.append(g[-1]==k)
            # settled: right for good from here to the end of the part
            w=np.where(~ok)[0]; st=(w[-1]+1 if len(w) else 0)*dt; (first if j==0 else late).append(st if ok[-1] else 99); leaps.append(np.sum(np.diff(ok.astype(int))==-1)); live.append(ok.mean())
            z=[same(q,k) for q in S[b0:b0+48]]; mp.append(np.mean(z)); w=np.where(~np.array(z))[0]
            if j: off.append(next((q for q in range(48) if all(z[q:q+4])),48))
    p=lambda v:f'{np.median(v):.1f}/{np.percentile(v,90):.1f}'
    return f'right for good, first {p(first)} s, change {p(late)} s | end {100*np.mean(end):.0f} % (name {100*np.mean(exact):.0f} %) | time right {100*np.mean(live):.0f} % | leaps {np.mean(leaps):.2f} | song map {100*np.mean(mp):.0f} %, change off {p(off)} beats'
if __name__=='__main__': print(score(sys.argv[1],sys.argv[2]))
