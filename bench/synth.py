# a voice made of a glottal pulse, noise and formants, so the true pitch is known and the same voice can be "sung" at any other pitch
import numpy as np, scipy.signal as ss
SR=48000
V={'a':[(730,80),(1090,90),(2440,120),(3400,180),(4500,250)],'i':[(270,60),(2290,100),(3010,120),(3600,180),(4600,250)],'o':[(450,70),(800,80),(2830,120),(3500,180),(4500,250)]}
def lfpulse(ph):                       # Rosenberg-like flow derivative with a sharp closure
    o=0.6; x=np.zeros_like(ph); a=ph<o; t=ph[a]/o
    x[a]=(2*t-3*t*t)*2.2
    r=(ph>=o); x[r]=-2.2*np.exp(-(ph[r]-o)*28)
    return x
def voice(midi,vowel='a',breath=0.02,seed=1,os=4):
    """midi: per-sample pitch at SR"""
    n=len(midi); m=np.interp(np.arange(n*os)/os,np.arange(n),midi); f=440*2**((m-69)/12)
    ph=np.cumsum(f/(SR*os)); g=lfpulse(ph%1.0); g=ss.resample_poly(g,1,os,window=('kaiser',10))[:n]
    rng=np.random.default_rng(seed); nz=rng.standard_normal(n); p1=ph[::os][:n]%1; nz=nz*(0.4+0.6*(p1<0.6))
    x=g+breath*nz*6
    for F,B in V[vowel]:
        r=np.exp(-np.pi*B/SR); w=2*np.pi*F/SR; a=[1,-2*r*np.cos(w),r*r]; x=ss.lfilter([sum(a)],a,x)
    h=ss.butter(1,2500/(SR/2),'high'); air=ss.lfilter(*h,g+breath*nz*10)       # the brightness above the formants a real, close microphone hears
    return x+0.012*air*np.abs(x).max()/np.abs(air).max()*3
def curve(sec,base,vib=0,rate=5.5,drift=0,seed=3,jit=0):
    n=int(sec*SR); t=np.arange(n)/SR; rng=np.random.default_rng(seed)
    j=ss.lfilter([1-0.995],[1,-0.995],rng.standard_normal(n)); j=j/j.std() if jit else j*0
    return base+vib*np.sin(2*np.pi*rate*t)+drift*(t/sec-0.5)+jit*j
