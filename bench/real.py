import sys; from m import *
# real voices, 48 kHz mono, e.g. from github.com/MTG/sms-tools-materials (sounds/singing-female, vignesh, soprano-E4, speech-*)
DIR,FILES=sys.argv[1],sys.argv[2:]
def world(x):
    f,t=pw.harvest(x,SR,f0_floor=65,f0_ceil=1000,frame_period=2); return t,pw.stonemask(x,f,t,SR)
clis=[('studio','./cli',{}),('live','./cli',{'live':1})]
for n in FILES:
    x,_=sf.read(f'{DIR}/{n}.wav'); 
    x=x[:SR*8]
    t,F=world(x); T2,P=f0(x)
    print(f'== {n}: {len(x)/SR:.1f} s, voiced {np.mean(F>0)*100:.0f} %, HNR {hnr(x):.1f}')
    for name,cli,k in clis:
        y,tr,e=run(cli,x,retune=1,**k)
        # tracking against Praat, moments where Praat and WORLD agree
        a=np.interp(T2,t,F); ok=(P>0)&(a>0)&(abs(1200*np.log2(np.maximum(P,1)/np.maximum(a,1)))<30)
        s=np.interp(T2*SR,tr[:,0],tr[:,1]); lag=0
        best=9e9
        for l in range(0,1500,48):
            k0=np.clip(np.searchsorted(tr[:,0],T2*SR+l),0,len(tr)-1); s=tr[k0,1]; g=(s>0)&ok; d=1200*abs(s-mid(P))/12; v=np.median(d[g]) if g.any() else 9e9
            if v<best: best=v; keep=(g,d,l)
        g,d,l=keep
        ty,Fy=world(y); vo=Fy>0; c=100*mid(Fy[vo]); off=abs(c-100*np.round(c/100))
        still=np.r_[False,abs(np.diff(c))<4]
        print(f'  {name:7s} missed {100*np.mean(tr[np.clip(np.searchsorted(tr[:,0],T2*SR+l),0,len(tr)-1),1][ok]<=0):4.1f} %, wrong octave {100*np.mean(d[g]>200):4.1f} %, median {np.median(d[g]):.1f} c | out: on the note within 10 c {100*np.mean(off<10):.0f} %, 25 c {100*np.mean(off<25):.0f} %, HNR {hnr(y):.1f}, peak {abs(y).max():.2f} in {abs(x).max():.2f}')
        sf.write(f'/tmp/{n}_{name}.wav',y,SR)
