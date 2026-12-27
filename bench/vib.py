from m import *
print('--- pure accuracy: clean voice, vibrato and a glide, no jitter')
for base,vib,dr in ((45,.3,0),(57.3,.5,0),(69.2,.6,0),(78.4,.6,0),(60,0,12)):
    m=curve(3,base,vib,drift=dr); x=voice(m,breath=0.002); x=x/abs(x).max()*.5
    for k in ({},{'live':1}):
        y,t,e=run('./cli',x,**k); kk=t[:,1]>0; s=t[kk,0].astype(int)[200:-200]; est=t[kk,1][200:-200]; ref=mid(440*2**((m-69)/12))
        r=min((np.median(abs(est-np.interp(s-l,np.arange(len(m)),m))),l) for l in range(-240,480,6)); d=100*abs(est-np.interp(s-r[1],np.arange(len(m)),m))
        print(f'{base} vib {vib} glide {dr} {k}: median {np.median(d):.3f} c, 95% {np.percentile(d,95):.3f} c, shift {r[1]/48:.2f} ms')
print('--- VIBRATO: a note 30 cents flat with vibrato, HARD')
for base,vib,rate in ((48,.4,5.2),(57,.6,5.8),(69,.8,6.2),(64,.25,5),(62,.7,4.6)):
    m=curve(3,base-.3,vib,rate=rate,jit=.03); x=voice(m); x=x/abs(x).max()*.5
    for k in ({},{'live':1}):
        for V in (0,1,2):
            y,t,e=run('./cli',x,retune=1,vibrato=V,**k); T,F=f0(y,hz(base)/1.7,hz(base)*1.7); g=(F>0)&(T>.4)&(T<2.6); c=mid(F[g])-base; tt=T[g]
            A=np.c_[np.ones(g.sum()),np.cos(2*np.pi*rate*tt),np.sin(2*np.pi*rate*tt)]; q=np.linalg.lstsq(A,c,rcond=None)[0]; amp=np.hypot(q[1],q[2]); ph=np.arctan2(q[1],q[2]); res=np.std(c-A@q)
            print(f'{base} vib {vib}@{rate} {"LIVE" if k else "STUDIO"} V={V}: middle {100*q[0]:+.1f} c, width {100*amp:.0f} c (want {100*vib*V:.0f}), late {ph/(2*np.pi*rate)*-1000:+.0f} ms, rest {100*res:.1f} c')
