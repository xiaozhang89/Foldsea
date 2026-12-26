"""Measure a project's own percussive transients. Used only to place the duet obstacles."""
import sys
import numpy as np
from scipy import signal
import soundfile as sf
from pathlib import Path
p=Path(__file__).resolve().parent/'Music'
x,s=sf.read(p/((sys.argv[1] if len(sys.argv)>1 else 'Together')+'.wav'),dtype='float32')
x=x.mean(1)
f,t,y=signal.stft(x,fs=s,nperseg=1536,noverlap=1296)
x=np.log1p(120*np.abs(y))
for mi,ma in [(25,160),(160,2000),(2000,12000),(25,12000)]:
    d=np.maximum(np.diff(x[(f>mi)&(f<=ma),:],axis=1),0).mean(0)
    d=d/(np.std(d)+1e-8)
    a=signal.correlate(d-d.mean(),d-d.mean(),method='fft')[len(d)-1:]
    a=a/a[0]
    peaks=signal.find_peaks(a[60:230],distance=3)[0]+60
    print(mi,ma,[(round(60/(.005*int(i)),2),round(float(a[i]),3)) for i in sorted(peaks,key=lambda v:-a[v])[:6]])
    if mi==25 and ma==12000:
        for begin in [0,4,20,40,60,75]:
            tau=np.arange(len(d))*.005
            cut=d[(tau>=begin)&(tau<begin+8)]
            peaks=signal.find_peaks(cut,distance=15,prominence=1.23)[0]
            print(begin,' '.join(f'{begin+i*.005:.3f}' for i in sorted(sorted(peaks,key=lambda k:-cut[k])[:22])))
        for bpm in (75,100,120,125,128,130,135,140,144,145,148,150,152,155,160,180):
            e=abs(np.mean(d*np.exp(2j*np.pi*bpm/60*tau)))
            print(bpm,round(float(e),3),end=' / ')
        print()
