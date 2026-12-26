from pathlib import Path
import soundfile as sf, numpy as np
r=Path(__file__).resolve().parent.parent
for n,overlap in [('Drift',3.1),('Flight',.385),('Unbound',.27),('Together',.7)]:
    x,s=sf.read(r/f'Dev/Music/{n}.wav',dtype='float32')
    assert s==48000 and x.shape[1]==2
    d=int(s*overlap)
    t=np.linspace(0,np.pi*.5,d)[:,None]
    # The end morphs into the opening, which has already advanced by d samples
    # at wrap. Place the overlap away from the play head when starting.
    if n=='Together':
        # Keep the downbeat fixed. A full run ends before the 88-second tail.
        y=x.copy()
        y[-d:]*=np.cos(t)
    else:
        y=x[d:].copy()
        y[-d:]=x[-d:]*np.cos(t)+x[:d]*np.sin(t)
    y*=min(.9/abs(y).max(),.139/np.sqrt((y*y).mean()))
    print(n, y.shape,'rms',np.sqrt((y*y).mean()),'peak',abs(y).max(),'jump',abs(y[0]-y[-1]))
    (y*32767).clip(-32767,32767).astype('<i2').tofile(r/f'Content/Folio/Audio/{n}.stereo')