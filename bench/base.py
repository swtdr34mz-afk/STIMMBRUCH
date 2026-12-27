import sys; from m import *
cli=sys.argv[1]; extra=dict(a.split('=') for a in sys.argv[2:])
print('--- accuracy of the detector (cents), true contour known')
for base,vib,jit in ((45,0,0),(57.3,0.5,0.06),(69.2,0.6,0.06),(78.4,0.4,0.06)):
    m=curve(3,base,vib,jit=jit); x=voice(m); x=x/abs(x).max()*0.5
    y,t,e=run(cli,x,**{**extra,'low':70})
    k=t[:,1]>0; s=t[k,0].astype(int); est=t[k,1]
    best=min(((np.median(abs(est[200:-200]-np.interp(s[200:-200]-l,np.arange(len(m)),m))),l) for l in range(0,14000,24)))
    d=100*(est[200:-200]-np.interp(s[200:-200]-best[1],np.arange(len(m)),m))
    print(f'base {base}: median |err| {np.median(abs(d)):.2f} c, 95% {np.percentile(abs(d),95):.2f} c, >50c {100*np.mean(abs(d)>50):.2f} %, seen {best[1]/48:.1f} ms late; {e}')
print('--- sung 40 cents flat, tuned; against the same voice really sung there')
for base in (45,52,60,69,76):
    for v in 'ai':
        m=curve(2.5,base-0.4,0.0,jit=0.04); x=voice(m,v); g=0.5/abs(x).max(); x*=g; ref=voice(curve(2.5,base,0,jit=0.0),v)*g
        y,t,e=run(cli,x,**{**extra,'retune':1}); T,F=f0(y[9600:-9600],hz(base)/1.6,hz(base)*1.6); F=F[F>0]; c=100*(mid(F)-base)
        l,be=lsd(y[9600:-9600],ref[9600:-9600]); Hx,Hy,Hr=[hnr(q[9600:-9600]) for q in (x,y,ref)]
        print(f'{base}{v}: off {np.median(c):+.2f} c, spread {np.std(c):.2f} c, HNR in {Hx:.1f} out {Hy:.1f} ref {Hr:.1f} dB, spectrum {l:.2f} dB, top octave {be[-3:].mean()-be[3:12].mean():+.2f} dB, buzz out {buzz(y,hz(base)):.2f} ref {buzz(ref,hz(base)):.2f}')
