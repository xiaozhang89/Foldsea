"""Create clean player + source archives and verify all member checksums."""
from pathlib import Path
import argparse, hashlib, zipfile
root=Path(__file__).resolve().parent.parent
release=root/"Release"
release.mkdir(exist_ok=True)
parser=argparse.ArgumentParser()
parser.add_argument("kind",choices=["player","source","sums","all"])
parser.add_argument("--extract",action="store_true",help="Extract a fresh copy under Dev/InstallTest for QA.")
parser.add_argument("--stage",type=Path,default=Path("Release/Windows"),help="Clean game root inside the project.")
parser.add_argument("--test-subdir",type=Path,default=Path("InstallTest"),help="New subdirectory of Dev for extraction.")
opt=parser.parse_args()
stage=(root/opt.stage).resolve()
test=(root/"Dev"/opt.test_subdir).resolve()
if not stage.is_relative_to(root) or not test.is_relative_to(root/"Dev"):
    raise ValueError("Use locations inside the project.")

def archive(dest,base,files,prefix):
    names=set()
    with zipfile.ZipFile(dest.with_suffix(".part"),"w",compression=zipfile.ZIP_DEFLATED,compresslevel=6) as z:
        for f in sorted(files):
            if not f.is_file(): raise FileNotFoundError(f)
            relative=f.relative_to(base)
            assert not f.is_symlink() and f.resolve().is_relative_to(base.resolve())
            key=(Path(prefix)/relative).as_posix()
            assert key.casefold() not in names,key
            names.add(key.casefold())
            z.write(f,key)
    with zipfile.ZipFile(dest.with_suffix(".part")) as z:
        broken=z.testzip()
        if broken: raise ValueError(broken)
    dest.with_suffix(".part").replace(dest)
    print(dest.name,"%.1f MiB"%(dest.stat().st_size/1048576),len(names),"files verified",flush=True)

def player():
    files=[f for f in stage.rglob("*") if f.is_file()]
    assert (stage/"Foldrunner.exe").is_file()
    assert (stage/"折海 · 游玩说明.txt").is_file()
    assert (stage/"Foldrunner/Binaries/Win64/Foldrunner-Win64-Shipping.exe").is_file()
    assert (stage/"Engine/Extras/Redist/en-us/vc_redist.x64.exe").is_file()
    assert (stage/"Foldrunner/Content/Paks/Foldrunner-Windows.pak").is_file()
    for file in files:
        if set(file.relative_to(stage).parts)&{"Saved","Dev","Logs","Intermediate"} or file.suffix.lower() in [".log",".pdb",".tmp",".sav"]:
            raise RuntimeError("Use a fresh stage, unexpected data in "+str(file))
    dest=release/"Foldsea-Win64.zip"
    archive(dest,stage,files,"Foldsea")
    if opt.extract:
        if (test/"Foldsea").exists(): raise RuntimeError("Use a fresh test directory.")
        with zipfile.ZipFile(dest) as z: z.extractall(test)
        for src in files:
            copy=test/"Foldsea"/src.relative_to(stage)
            if digest(copy)!=digest(src): raise RuntimeError("Extracted file differs from "+str(src))
        print("Extraction and comparison passed.",flush=True)

def source():
    files=[root/i for i in ["Foldrunner.uproject","README.md",".gitignore",".gitattributes","Build/Windows/Application.ico"]]
    files.extend(root/"Dev"/i for i in [
        "Build.ps1","Env.ps1","Native.ps1","Ship.ps1","MakeGame.ps1","Dress.ps1","Manual.txt",
        "MakeArt.ps1","MakeArt.py","OpenEditor.ps1","Play.ps1","CheckGame.ps1","Test.ps1","SimTest.cpp",
        "Typeset.py","Sfx.py","Mix.py","Film.py","Trailer.py","Capture.ps1","Deliver.py","Tests/Feel.cpp","Tests/Feel.ps1",
        "Tests/Mechanics.cpp","Tests/Audit.cpp","Tests/Duet.cpp","Tests/Package.ps1","Hero/MakeIcon.cjs","Music/Drift.wav","Music/Flight.wav","Music/Unbound.wav","Music/Together.wav","BeatCheck.py"])
    for folder in ["Config","Source","Content","Dev/Sources","Docs"]:
        files.extend(f for f in (root/folder).rglob("*") if f.is_file() and f.suffix.lower() in
                    [".cpp",".cs",".h",".ini",".umap",".uasset",".pcm",".stereo",".atlas",".ttf",".txt",".md",".png",".jpg",".webp"])
    archive(release/"Foldsea-Source.zip",root,files,"Foldrunner")

def digest(file):
    h=hashlib.sha256()
    with file.open("rb") as f:
        for block in iter(lambda: f.read(1024*1024),b""): h.update(block)
    return h.hexdigest()

def sums():
    exports={f.name:f for f in release.iterdir() if f.is_file() and f.suffix.lower() in [".zip",".mp4",".png",".md"]}
    # Only the files in the validated distribution are part of this manifest.
    with zipfile.ZipFile(release/"Foldsea-Win64.zip") as z:
        for member in z.namelist():
            rel=Path(member).relative_to("Foldsea")
            assert ".." not in rel.parts
            release_file=release/"Windows"/rel
            if digest(release_file)!=hashlib.sha256(z.read(member)).hexdigest():
                raise ValueError("Installed file differs from archive: "+str(rel))
            exports["Windows/"+rel.as_posix()]=release_file
    data="".join(digest(f)+"  "+key+"\n" for key,f in sorted(exports.items()))
    (release/"SHA256SUMS.txt").write_text(data,encoding="utf-8",newline="\n")
    print("Recorded",len(exports),"SHA-256 checksums.")

if opt.kind in ["player","all"]: player()
if opt.kind in ["source","all"]: source()
if opt.kind in ["sums","all"]: sums()
