import numpy as np, subprocess, soundfile as sf, parselmouth, scipy.signal as ss, sys, os
sys.path.insert(0,os.path.dirname(__file__)); from synth import *
import pyworld as pw
def run(cli,x,**k):
    x.astype('<f4').tofile('/tmp/i.f32'); r=subprocess.run([cli,'/tmp/i.f32','/tmp/o.f32']+[f'{a}={b}' for a,b in k.items()],capture_output=True,text=True)
    if r.returncode: raise Exception(r.stderr)
    return np.fromfile('/tmp/o.f32','<f4').astype(float), np.loadtxt('/tmp/o.f32.txt'), r.stderr.strip()
def f0(x,lo=70,hi=1000):
    s=parselmouth.Sound(x,SR); p=s.to_pitch_ac(time_step=0.005,pitch_floor=lo,pitch_ceiling=hi,very_accurate=True); return p.xs(),p.selected_array['frequency']
def hnr(x,lo=75): h=parselmouth.Sound(x,SR).to_harmonicity_cc(0.01,lo); v=h.values[h.values>-100]; return np.mean(v[v>3]) if (v>3).any() else -99
def lsd(a,b,lo=100,hi=16000,frm=2048):
    """how far two sounds' long smoothed spectra are apart, dB"""
    A=ss.welch(a,SR,nperseg=frm)[1];B=ss.welch(b,SR,nperseg=frm)[1];f=ss.welch(a,SR,nperseg=frm)[0]
    # third-octave bands
    e=[];c=lo
    while c<hi:
        k=(f>=c)&(f<c*2**(1/3)); 
        if k.any(): e.append(10*np.log10((A[k].sum()+1e-20)/(B[k].sum()+1e-20)))
        c*=2**(1/3)
    e=np.array(e); return np.sqrt(np.mean((e-e.mean())**2)), e
def buzz(x,f,lo=6000):
    """how much the hiss above lo goes on and off with the pitch: modulation depth at f (0 none)"""
    b=ss.butter(4,lo/(SR/2),'high',output='sos'); e=ss.sosfiltfilt(b,x)**2; e=e[4800:-4800]; w=np.hanning(len(e)); t=np.arange(len(e))/SR
    return 2*abs(np.sum(w*e*np.exp(-2j*np.pi*f*t)))/np.sum(w*e)
def bands(x,y):
    r=[]
    for lo,hi in ((80,1000),(1000,4000),(4000,8000),(8000,16000)):
        s=ss.butter(4,[lo/(SR/2),hi/(SR/2)],'band',output='sos'); a=ss.sosfiltfilt(s,x)[9600:-9600]; b=ss.sosfiltfilt(s,y)[9600:-9600]
        r.append(10*np.log10(np.sum(a*a)/np.sum((a-b)**2)))
    return r
hz=lambda m:440*2**((m-69)/12); mid=lambda f:69+12*np.log2(np.maximum(f,1e-9)/440)
