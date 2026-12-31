import sys; from m import *
cli=sys.argv[1]; L=[];B=[];H=[]
for base in (45,52,57,64,71):
    for v in 'aio':
        for off in (-0.45,0.45):
            m=curve(1.6,base+off,0,jit=.03); x=voice(m,v,breath=.04); g=.5/abs(x).max(); x*=g; ref=voice(curve(1.6,base,0,jit=.03),v,breath=.04)*g
            y,t,e=run(cli,x,retune=1); a=y[9600:-9600]; b=ref[9600:-9600]; l,_=lsd(a,b); L.append(l); B.append(buzz(a,hz(base))-buzz(b,hz(base))); H.append(hnr(a)-hnr(b))
print(cli,f'spectrum {np.mean(L):.2f} dB, buzz {np.mean(np.abs(B)):.3f}, HNR {np.mean(H):+.2f}')
