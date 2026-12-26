"""Encode real UE viewport captures and the matching in-game stereo mix.
Example: python Dev/Film.py --part run
Requires FFmpeg + ffprobe on PATH and NumPy. Never synthesizes video frames.
"""
import argparse
import json
import math
import subprocess as sp
import time
import zlib
import sys
import shutil
from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parent.parent
RELEASE = ROOT / "Release"
MEDIA = ROOT / "Dev/Media"
LOGS = ROOT / "Dev/Logs"
for folder in [RELEASE, MEDIA, LOGS]:
    folder.mkdir(parents=True, exist_ok=True)
parser = argparse.ArgumentParser()
parser.add_argument("--part", choices=["run","stills","remux"], default="run")
parser.add_argument("--name", choices=["Run","Dragon","Duet","Probe","Proof"], default="Run")
parser.add_argument("--crf",type=float,default=16.5)
parser.add_argument("--lz4",action="store_true")
parser.add_argument("--wait",action="store_true",help="Start encoder in parallel with a new capture")
parser.add_argument("--shots",type=Path, default=ROOT / "Dev/MasterCapture/Foldrunner/Dev/Shots")
parser.add_argument("--frames", type=int, nargs="*", default=[100,384,828,1422,2145,3440,4996,6072])
parser.add_argument("--threads", type=int, default=3)
args=parser.parse_args()
if args.lz4:
    sys.path.insert(0,str(ROOT/"Dev/MediaTools"))
    import lz4.block
if args.name in ["Probe","Proof"]:RELEASE=MEDIA
NAMES={"Run":"归潮之旅","Dragon":"逐龙解印","Duet":"比翼双行","Probe":"检查","Proof":"样片"}
SHOTS=args.shots
if args.wait:
    start=time.perf_counter()
    while not (SHOTS/"Resolution.txt").is_file() or not (SHOTS/("film_00000."+("lbgra" if args.lz4 else "zbgra"))).is_file():
        if (SHOTS/"CaptureError.txt").exists() or time.perf_counter()-start>210:
            raise RuntimeError("No frames arrived from the game.")
        time.sleep(.25)
W,H=map(int,(SHOTS/"Resolution.txt").read_text(encoding="utf-8-sig").split())
RATE=60
HZ=48000
SPF=HZ//RATE
ff=["ffmpeg","-nostdin","-hide_banner","-loglevel","error","-y","-filter_threads","2"]
def meta():
    path=SHOTS/"Film.txt"
    if not path.exists(): return None
    parts=path.read_text(encoding="utf-8-sig").split()
    if len(parts)!=9: return None
    frames,fps,size,saved=map(int,parts[:4])
    assert fps==RATE and size==frames*SPF*4 and saved==1,parts
    assert (SHOTS/"Film.s16le").stat().st_size==size
    return frames

def source(i):
    return SHOTS/("film_%05d.%s"%(i,"lbgra" if args.lz4 else "zbgra"))

def raw(i):
    frame=source(i).read_bytes()
    data=lz4.block.decompress(frame,uncompressed_size=W*H*4) if args.lz4 else zlib.decompress(frame)
    if len(data)!=W*H*4: raise ValueError(f"Incomplete frame {i}")
    return data

def whole():
    i=0
    limit=meta()
    while True:
        if limit is not None and i>=limit: break
        start=time.perf_counter()
        while not source(i+1).exists():
            limit=meta()
            if limit is not None: break
            if (SHOTS/"CaptureError.txt").exists() or time.perf_counter()-start>210:
                raise RuntimeError("Capture interrupted at %d"%i)
            time.sleep(.18)
        if limit is not None and i>=limit: break
        yield i
        i+=1

def encode(name,indices):
    now=time.perf_counter()
    output=MEDIA/(name+".picture.mp4")
    command=ff+["-f","rawvideo","-pixel_format","bgra","-video_size",f"{W}x{H}","-framerate",str(RATE),
            "-i","pipe:0","-an","-vf","scale=out_color_matrix=bt709:in_range=full:out_range=tv,format=yuv420p",
            "-c:v","libx264","-preset","veryfast","-crf",str(args.crf),"-threads",str(args.threads),"-g","120",
            "-color_primaries","bt709","-color_trc","bt709","-colorspace","bt709",str(output)]
    n=0
    weak=[]
    contrast=999.0
    with (LOGS/f"{name}.x264.log").open("wb") as log:
        job=sp.Popen(command,stdin=sp.PIPE,stderr=log)
        try:
            for i in indices:
                frame=raw(i)
                view=np.frombuffer(frame,dtype=np.uint8).reshape((H,W,4))[::24,::24,:3]
                spread=float(np.std(view))
                contrast=min(contrast,spread)
                if spread<4.0: weak.append(i)
                job.stdin.write(frame)
                n+=1
                if n%60==0 or n==1:
                    elapsed=time.perf_counter()-now
                    (LOGS/f"{name}.encode.txt").write_text(f"Frame {n}, source {i}, {n/elapsed:.2f} fps, {elapsed:.1f} s, min std {contrast:.1f}")
        finally:
            job.stdin.close()
            if job.wait()!=0: raise RuntimeError("See FFmpeg log")
    assert n and not weak,weak[:12]
    report=f"{n} frames. Min channel std {contrast:.2f}. No blank frames. Encoded in {time.perf_counter()-now:.1f} s."
    (LOGS/f"{name}.encode.txt").write_text(report)
    print(report,flush=True)
    return n

def sound(name):
    audio=np.fromfile(SHOTS/"Film.s16le",dtype="<i2").reshape(-1,2)
    assert audio.shape[0]==meta()*SPF
    y=audio.astype(np.float32)
    fade_in=min(int(.10*HZ),len(y)//5)
    fade_out=min(int(1.35*HZ),len(y)//3)
    y[:fade_in]*=np.linspace(0,1,fade_in).reshape(-1,1)
    y[-fade_out:]*=np.linspace(1,0,fade_out).reshape(-1,1)
    effects=SHOTS/"Effects.s16le"
    if effects.is_file():
        assert effects.stat().st_size==audio.nbytes
        shutil.copyfile(effects,MEDIA/(name+".FX.s16le"))
    peak=float(np.max(np.abs(y)))
    rms=float(np.sqrt(np.mean(y*y)))
    assert peak>0
    gain=min(1.44,28750/peak)
    path=MEDIA/(name+".mix.s16le")
    np.rint(y*gain).astype("<i2").tofile(path)
    print(f"{name} peak {peak/32768:.3f}, RMS {rms/32768:.4f}, master gain {20*math.log10(gain):+.1f} dB",flush=True)
    return path

# Each timestamp is a frame number, including the 2.5 second opening.
# These optional MP4 chapters remain useful in players with a chapter menu.
CHAPTERS={
    "Run":[(0,"折海 · 归潮之旅"),(256,"空格起跳 · S 点水生花"),(443,"S 滑过蓝门"),
        (598,"Shift 冲破晶墙"),(715,"E 或 W 向右翻面"),(1186,"断桥起跳 · 踏鲲穿三环"),
        (1791,"金边支路 · 双倍得分"),(2093,"风帆与弹板"),(3270,"星盘启转"),
        (4788,"灯海疾行"),(5448,"最后一折"),(5965,"潮归云海")],
    "Dragon":[(0,"折海 · 逐龙解印"),(283,"F 反弹火珠"),(635,"追龙过弯"),
        (928,"金凤再临"),(1392,"三次完美补回溯"),(1845,"连破两印"),(2546,"第六道锁"),
        (2955,"双珠连发 · 解印"),(3270,"踏鲲与龙同行"),(3811,"纸莲与空环"),(4620,"龙归沧海")],
    "Duet":[(0,"折海 · 比翼双行"),(254,"左右轮流出手"),(672,"两次齐跳 · 金线化翼"),
        (892,"同滑与反向动作"),(1468,"交换起手"),(2044,"错落节拍"),(2620,"一滑一跳"),
        (3196,"三拍一换"),(3772,"合拍与齐跳"),(4348,"最后六拍"),(4976,"比翼同归")]
}
def chapters(name,frames):
    cuts=[(t,label) for t,label in CHAPTERS.get(name,[]) if t<frames]
    if not cuts: return []
    items=[";FFMETADATA1"]
    for i,(start,label) in enumerate(cuts):
        end=cuts[i+1][0] if i+1<len(cuts) else frames
        items += ["[CHAPTER]","TIMEBASE=1/60","START="+str(start),"END="+str(end),"title="+label]
    path=MEDIA/(name+".ffmetadata")
    path.write_text("\n".join(items)+"\n",encoding="utf-8",newline="\n")
    return ["-f","ffmetadata","-i",str(path),"-map_chapters","2"]

def mux(name):
    audio=sound(name)
    n=meta()
    dest=RELEASE/("Foldsea-"+name+".mp4")
    movie=MEDIA/(name+".master.mp4")
    sp.run(ff+["-i",str(MEDIA/(name+".picture.mp4")),"-f","s16le","-ar",str(HZ),"-ac","2","-i",str(audio),*chapters(name,n),
               "-map","0:v:0","-map","1:a:0","-c:v","copy","-c:a","aac","-b:a","256k","-ar",str(HZ),
               "-metadata","title=折海 · FOLDSEA  |  "+NAMES[name],
               "-metadata","comment=Unreal Engine 5.9  |  Synchronous in-engine capture",
               "-movflags","+faststart",str(movie)],check=True)
    report=sp.check_output(["ffprobe","-v","error","-show_entries",
        "stream=codec_name,width,height,pix_fmt,r_frame_rate,nb_frames,duration,sample_rate,channels:format=duration,size",
        "-of","json",str(movie)])
    (LOGS/f"{name}.streams.json").write_bytes(report)
    streams=json.loads(report)["streams"]
    v,a=streams[:2]
    toc=json.loads(sp.check_output(["ffprobe","-v","error","-show_chapters","-of","json",str(movie)]))["chapters"]
    expected=[(t,label) for t,label in CHAPTERS.get(name,[]) if t<n]
    assert len(toc)==len(expected)
    for item,(t,label) in zip(toc,expected):
        assert item["tags"]["title"]==label and abs(float(item["start_time"])-t/RATE)<.002
    assert int(v["nb_frames"])==n and v["width"]==W and v["height"]==H and v["r_frame_rate"]=="60/1"
    assert a["channels"]==2 and int(a["sample_rate"])==HZ and abs(float(a["duration"])-n/RATE)<.025
    movie.replace(dest)
    print(f"{dest.name} {n/RATE:.3f}s {dest.stat().st_size/(1024**2):.2f} MiB",flush=True)

def stills():
    folder=MEDIA/("Stills"+args.name)
    folder.mkdir(exist_ok=True)
    for i in args.frames:
        if not source(i).exists(): continue
        path=folder/("frame_%05d.png"%i)
        sp.run(ff+["-f","rawvideo","-pix_fmt","bgra","-s",f"{W}x{H}","-i","pipe:0","-frames:v","1",
                  "-pix_fmt","rgb24","-threads","2",str(path)],input=raw(i),check=True)
        print(path.name,flush=True)

if args.part=="stills": stills()
if args.part=="run":
    frames=encode(args.name,whole())
    assert frames==meta()
    mux(args.name)
if args.part=="remux":
    mux(args.name)
