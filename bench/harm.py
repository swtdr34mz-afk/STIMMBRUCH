from m import *
print('harmony alone, C major, root sung')
for base in (48,55,60,67,72):
    m=curve(1.8,base-.25,.3,jit=.04); x=voice(m,'a',breath=.03); g=.5/abs(x).max(); x*=g
    for st,semi in ((2,None),(4,None),(7,12),(-7,-12),(-3,None)):
        maj=[0,2,4,5,7,9,11]; i=maj.index(base%12); to=i+st; want=12*(base//12)+12*(to//7)+maj[to%7]
        for cli,k in (('./cli',{'scale':0}),('./cli',{'scale':0,'live':1})):
            y,t,e=run(cli,x,retune=1,h1=st,lead=0,**k); a=y[14400:-14400]; T,F=f0(a,hz(want)/1.5,hz(want)*1.5); F=F[F>0]
            ref=voice(curve(1.8,want,0,jit=.04),'a',breath=.03)[14400:-14400]
            l,_=lsd(a,ref); c=100*(mid(F)-want) if len(F) else np.array([999]); print(f'{base} step {st:+d}: {np.median(c):+.1f} c spread {np.std(c):.1f}, HNR {hnr(a,60):.1f} ref {hnr(ref,60):.1f}, spectrum {l:.1f}, buzz {buzz(a,hz(want)):.2f} ref {buzz(ref,hz(want)):.2f} level {20*np.log10(a.std()/x.std()):+.1f}',end=' | ')
        print()
