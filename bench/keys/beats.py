"""beats with drums, bass, chords and a melody, and the keys they are in"""
import numpy as np, scipy.signal as ss, sys; SR=44100
PR={'min':[[(0,'m'),(8,'M'),(3,'M'),(10,'M')],[(0,'m'),(5,'m'),(7,'m'),(0,'m')],[(0,'m'),(10,'M'),(8,'M'),(7,'m')],[(0,'m'),(3,'M'),(10,'M'),(5,'m')],[(0,'m'),(8,'M'),(5,'m'),(7,'M')]],
    'maj':[[(0,'M'),(7,'M'),(9,'m'),(5,'M')],[(0,'M'),(9,'m'),(5,'M'),(7,'M')],[(9,'m'),(5,'M'),(0,'M'),(7,'M')],[(0,'M'),(5,'M'),(7,'M'),(5,'M')]]}
def env(n,a,d): t=np.arange(n)/SR; return np.minimum(1,t/a)*np.exp(-t/d)
def saw(f,n,nh=14,det=.0): t=np.arange(n)/SR; return sum(np.sin(2*np.pi*f*(1+det)*h*t+h)/h for h in range(1,nh) if f*h<9000)
def beat(plan,bpm,rng,cents=0,drums=1.0,kind='pad'):
    """plan: list of (root 0..11, 'min'/'maj', bars)"""
    b=60/bpm*SR; out=[]; truth=[]; tb=0
    for root,mode,bars in plan:
        pr=PR[mode][rng.integers(len(PR[mode]))]; truth.append((tb*60/bpm,root+(12 if mode=='min' else 0),tb))
        for bar in range(bars):
            deg,q=pr[bar%4]; n=int(4*b); x=np.zeros(n); r=root+deg; tr=[0,3,7] if q=='m' else [0,4,7]; F=lambda m:440*2**((m-69+cents/100)/12)
            base=48+(r%12)
            for k,iv in enumerate(tr+([10] if q=='m' and rng.random()<.3 else [])):
                nt=base+iv; 
                if kind=='pad': x+=.10*(saw(F(nt),n)+saw(F(nt),n,det=.004))*np.minimum(1,np.arange(n)/2000)
                else:
                    for s in range(8): 
                        if rng.random()<.6: a=int(s*b/2); m=min(n-a,int(b*1.2)); x[a:a+m]+=.22*saw(F(nt+12*rng.integers(0,2)),m,8)*env(m,.004,.35)
            low=28+(r%12)+ (12 if r%12<4 else 0)
            for s in (0,3,5) if rng.random()<.5 else (0,4): a=int(s*b/2); m=min(n-a,int(b*1.5)); t=np.arange(m)/SR; x[a:a+m]+=.55*np.tanh(1.8*np.sin(2*np.pi*F(low)*t))*env(m,.004,.5)
            sc=[0,2,3,5,7,8,10] if mode=='min' else [0,2,4,5,7,9,11]
            for s in range(8):
                if rng.random()<.45: a=int(s*b/2); m=min(n-a,int(b*.7)); x[a:a+m]+=.16*saw(F(72+root+(sc[rng.integers(7)] if rng.random()<.5 else tr[rng.integers(3)]+deg)%12),m,5)*env(m,.003,.18)
            for s in range(4):
                a=int(s*b); m=min(n-a,int(.35*SR)); t=np.arange(m)/SR; x[a:a+m]+=drums*.9*np.sin(2*np.pi*(48*t+7*(1-np.exp(-t*35))))*np.exp(-t*9)
                if s%2: m=min(n-a,int(.2*SR)); x[a:a+m]+=drums*.5*rng.standard_normal(m)*np.exp(-np.arange(m)/SR*22)+drums*.3*np.sin(2*np.pi*190*np.arange(m)/SR)*np.exp(-np.arange(m)/SR*25)
            for s in range(16): a=int(s*b/4); m=min(n-a,2000); h=rng.standard_normal(m); x[a:a+m]+=drums*.16*np.diff(h,prepend=0)*np.exp(-np.arange(m)/500)
            out.append(x); tb+=4
    x=np.concatenate(out); return x/abs(x).max()*.7,truth
