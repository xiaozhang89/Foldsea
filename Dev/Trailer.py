"""Cut the three 60 Hz in-engine tapes on the beat using only game audio and gameplay.
Run after Capture.ps1 for Run, Dragon and Duet. Requires FFmpeg, ffprobe and NumPy.
"""
import json
import math
import subprocess as sp
import time
from pathlib import Path
import numpy as np

ROOT=Path(__file__).resolve().parents[1]
MEDIA=ROOT/'Dev/Media'
OUT=ROOT/'Release'
LOG=ROOT/'Dev/Logs'
for directory in [MEDIA,OUT,LOG]: directory.mkdir(parents=True,exist_ok=True)
W,H,FPS=1920,1080,60
SR=48000
TICK=SR//FPS
BEAT=24
# Source, first viewport frame, length in quarter notes, local FX gain.
# Keep the player's on-screen prompts and transitions; all sources run at 1x.
SHOTS=[
    ('Run',       6, 8, 1.00),   # title into first footfall
    ('Run',     275,12, 0.93),   # jump, halo, lotus and slide
    ('Run',     625,10, 0.93),   # punch through glass and fold the bridge
    ('Run',    1236,12, 0.97),   # lotus, summon and three rings
    ('Run',    4819, 6, 0.92),   # lanterns
    ('Duet',    990,20, 0.78),   # a solo, synchronized slides, two countersteps, paired flight
    ('Dragon', 2984,20, 0.78),   # last two locks, phoenix and flight
    ('Dragon', 4596, 8, 1.04),   # cross the finish and salute
]
N=sum(beats*BEAT for _,_,beats,_ in SHOTS)
assert N==2304 and SR==FPS*TICK
FF=['ffmpeg','-nostdin','-loglevel','error','-hide_banner','-y']
def probe(path):
    return json.loads(sp.check_output(['ffprobe','-v','error','-show_entries',
        'stream=codec_name,width,height,pix_fmt,r_frame_rate,nb_frames,duration,sample_rate,channels:format=duration,size',
        '-of','json',str(path)]))

def sound():
    stems={}
    track=np.zeros((N*TICK,2),np.float32)
    pos=0
    cuts=[]
    for name,start,beats,gain in SHOTS:
        if name not in stems:
            video=probe(MEDIA/(name+'.picture.mp4'))['streams'][0]
            assert video['width']==W and video['height']==H and video['pix_fmt']=='yuv420p' and video['r_frame_rate']=='60/1'
            stems[name]=np.memmap(MEDIA/(name+'.FX.s16le'),dtype='<i2',mode='r').reshape(-1,2)
            assert len(stems[name])==TICK*int(video['nb_frames'])
        L=beats*BEAT
        f=stems[name][start*TICK:(start+L)*TICK].astype(np.float32)/32768
        assert len(f)==L*TICK
        taper=min(int(.025*SR),len(f)//4)
        envelope=np.sin(np.linspace(0,np.pi/2,taper,dtype=np.float32))**2
        f[:taper]*=envelope[:,None]
        f[-taper:]*=envelope[::-1,None]
        track[pos*TICK:(pos+L)*TICK]=f*gain
        cuts.append(dict(source=name,first=start,start_frame=pos,frames=L,start_time=round(pos/FPS,4)))
        pos+=L
    # The in-game track has a 270 ms overlap at its loop boundary. Cut on a
    # downbeat and include the original final chord and its natural decay.
    cue=int(round((44.766-.270)*SR))
    music=np.fromfile(ROOT/'Content/Folio/Audio/Unbound.stereo',dtype='<i2').reshape(-1,2)
    score=music[cue:cue+N*TICK].astype(np.float32)/32768
    assert pos==N and track.shape==score.shape
    # Preserve wide dynamics. Ease the last footsteps away as the camera turns.
    track[-int(1.70*SR):]*=np.linspace(1,.20,int(1.70*SR))[:,None]
    track*=.97
    track+=score*.82
    for length,head in [(.036,True),(.52,False)]:
        n=int(length*SR)
        fade=np.sin(np.linspace(0,np.pi/2,n))**2
        if head: track[:n]*=fade[:,None]
        else: track[-n:]*=fade[::-1,None]
    # One constant master gain. No per-shot normalization or time stretching.
    rms=float(np.sqrt(np.mean(track*track)))
    bound=float(np.max(np.abs(track)))
    gain=min(.865/bound,.127/rms)
    print('Cuts',len(SHOTS),'seconds',N/FPS,'gain (dB)',round(20*math.log10(gain),2),
          'peak',round(bound*gain,3),'RMS',round(rms*gain,3),flush=True)
    (LOG/'Preview.cuts.json').write_text(json.dumps(cuts,indent=2),encoding='utf-8')
    dest=MEDIA/'Preview.mix.s16le'
    np.rint(track*(gain*32767)).astype('<i2').tofile(dest)
    return dest

def video(mix):
    temp=MEDIA/'Preview.master.mp4'
    command=FF+['-f','rawvideo','-pixel_format','yuv420p','-video_size',f'{W}x{H}','-framerate',str(FPS),'-i','pipe:0',
        '-f','s16le','-ar',str(SR),'-ac','2','-i',str(mix),'-map','0:v:0','-map','1:a:0',
        '-c:v','libx264','-threads:v','4','-preset','fast','-crf','16.5','-g','120','-pix_fmt','yuv420p',
        '-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709',
        '-c:a','aac','-ar',str(SR),'-ac','2','-b:a','256k','-movflags','+faststart',
        '-metadata','title=折海  FOLDSEA  |  实机预告',
        '-metadata','comment=UE 5.9 gameplay at 1x speed. Music: Unbound. Effects from the game mixer.',
        str(temp)]
    begun=time.monotonic()
    with (LOG/'Preview.x264.log').open('wb') as log, sp.Popen(command,stdin=sp.PIPE,stderr=log) as writer:
        try:
            for name,start,beats,_ in SHOTS:
                n=beats*BEAT
                path=MEDIA/(name+'.picture.mp4')
                cmd=FF+['-ss','%.9f'%(start/FPS),'-threads','2','-i',str(path),'-map','0:v:0',
                        '-frames:v',str(n),'-an','-threads','1','-pix_fmt','yuv420p','-f','rawvideo','pipe:1']
                with sp.Popen(cmd,stdout=sp.PIPE) as reader:
                    count=0
                    try:
                        while True:
                            data=reader.stdout.read(1024*1024)
                            if not data: break
                            count+=len(data)
                            writer.stdin.write(data)
                    finally:
                        reader.stdout.close()
                    if reader.wait()!=0 or count!=W*H*3//2*n: raise RuntimeError(f'Invalid clip {name} {start}')
                print(f'{name} {start}..{start+n-1} ({n/FPS:.1f}s) rendered at {time.monotonic()-begun:.1f}s',flush=True)
        finally:
            writer.stdin.close()
        if writer.wait()!=0: raise RuntimeError('See Preview.x264.log')
    rec=probe(temp)
    vid,aud=rec['streams']
    assert int(vid['nb_frames'])==N and vid['r_frame_rate']=='60/1'
    assert int(aud['sample_rate'])==SR and aud['channels']==2 and abs(float(aud['duration'])-N/FPS)<.025
    (LOG/'Preview.streams.json').write_text(json.dumps(rec,indent=2),encoding='utf-8')
    sp.run(FF+['-xerror','-threads','3','-i',str(temp),'-f','null','-'],check=True)
    dest=OUT/'Foldsea-Preview.mp4'
    temp.replace(dest)
    print(dest.name,round(dest.stat().st_size/1048576,1),'MiB',flush=True)

if __name__=='__main__': video(sound())
