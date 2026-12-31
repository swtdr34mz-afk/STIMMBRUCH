import json,subprocess,collections,sys; from score import same
def off(exe,name):
    M=json.load(open(name+'/meta.json')); C=collections.Counter(); r=t=0
    for i,m in enumerate(M):
        S=list(map(int,subprocess.run([exe,f'{name}/{i}.f32'],capture_output=True,text=True).stdout.split('\n')[1].split()[1:])); tr=m['tr']
        for j in range(3): r+=sum(same(q,tr[j][1]) for q in S[tr[j][2]:tr[j][2]+48]); t+=48
        for j in (1,2):
            k0,k1,b=tr[j-1][1],tr[j][1],tr[j][2]
            if same(k0,k1): continue
            C[min((q-b for q in range(b-24,b+24) if same(S[q],k1) and not same(S[q-1],k1)),key=abs,default=None)]+=1
    return f'{100*r/t:.1f} % of the beats right; on the beat {C[0]} of {sum(C.values())}; '+str(sorted(C.items(),key=lambda x:(x[0] is None,x[0] or 0)))
for e in sys.argv[1:]: print(e,'train',off(e,'train')); print(e,'TEST ',off(e,'test'))
