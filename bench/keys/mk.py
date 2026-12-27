"""writes train/ and test/: forty songs each with two changes of key (python3 mk.py, a few minutes, 1 GB)"""
import json,os; from beats import *
for name,seed,N in (('train',5,40),('test',991,40)):
    rng=np.random.default_rng(seed); meta=[]; os.makedirs(name,exist_ok=True)
    for i in range(N):
        r=int(rng.integers(12)); m='min' if rng.random()<.65 else 'maj'; plan=[(r,m,12)]
        for j in range(2):
            mv=int(rng.choice([1,2,3,5,7,-2,-1,4])); r=(r+mv)%12; m='min' if rng.random()<.65 else 'maj'; plan.append((r,m,12))
        bpm=float(rng.integers(75,150)); c=float(rng.choice([0,0,0,-30,25])); x,tr=beat(plan,bpm,rng,c,kind='pad' if i%2 else 'arp')
        np.concatenate([[SR,bpm],x]).astype('<f4').tofile(f'{name}/{i}.f32'); meta.append(dict(bpm=bpm,c=c,tr=tr,T=len(x)/SR))
    json.dump(meta,open(f'{name}/meta.json','w'))
