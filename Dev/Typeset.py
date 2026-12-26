from pathlib import Path
from fontTools.ttLib import TTFont
from fontTools.varLib import instancer
from fontTools import subset
import shutil
root=Path(__file__).resolve().parent.parent
output=root/'Content/Folio/Fonts'
output.mkdir(parents=True,exist_ok=True)
f=root/'Dev/FontWork'
f.mkdir(parents=True,exist_ok=True)
s=root/'Dev/Sources'
for a in s.iterdir():
    if a.is_dir() and (a/'OFL.txt').exists():shutil.copyfile(a/'OFL.txt',output/(a.name+'-OFL.txt'))
for fn in (s/'barlowcondensed').glob('*.ttf'):
    shutil.copyfile(fn,f/fn.name)
source=''.join(p.read_text('utf8') for p in (root/'Source/Foldrunner').glob('*') if p.suffix in ['.cpp','.h'])
source+='折海归潮裂空天际鲲赤绫月白金乌霓夜山海巡游无尽每日一卷暂停无垠挑战风起跃云书归程星河竞逐潮汐天涯穿行云端游戏设置乘风起航键盘手柄章节一二三四五六七八九十百千万里冲刺跳跃滑铲转身前后左右上下巅峰退出继续试玩教程菜单冒险欢迎回家，。！、？（）「」【】｜·—'+''.join(chr(i) for i in range(32,255))
for d,name,fn in [('mashanzheng','MaShanZheng-Regular.ttf','Brush.ttf'),('notosanssc','NotoSansSC[wght].ttf','Text.ttf')]:
    font=TTFont(s/d/name)
    opts=subset.Options()
    opts.layout_features=[]
    opts.hinting=True
    cut=subset.Subsetter(options=opts)
    cut.populate(text=source)
    cut.subset(font)
    if 'fvar' in font:font=instancer.instantiateVariableFont(font,{'wght':600})
    font.save(f/fn)
    print(fn,len(font.getBestCmap()),(f/fn).stat().st_size)
# One fixed coverage atlas makes game HUD, editor, and distribution identical.
# Glyph bounds, baseline and advance are preserved separately to avoid drift.
import struct, re, math
from PIL import ImageFont, ImageDraw, Image
texts=''.join(re.findall(r'TEXT\("([^"\n]*)"\)',source))
atlas=Image.new('L',(4096,4096),0)
ink=ImageDraw.Draw(atlas)
ink.rectangle((0,0,9,9),fill=255)
lines=[]
x,y,h=14,4,12
faces=[('Text.ttf',56,'折海风危'),('Brush.ttf',256,'折海云行'),('BarlowCondensed-SemiBold.ttf',72,'FOLDSEA'),('BarlowCondensed-BoldItalic.ttf',128,'FOLDSEA')]
# Small-size coverage avoids aliasing against a one-pixel stroke.
faces += [('Text.ttf',26,'折海风危'),('Brush.ttf',70,'折海云行'),('BarlowCondensed-SemiBold.ttf',32,'FOLDSEA'),('BarlowCondensed-BoldItalic.ttf',56,'FOLDSEA')]
wanted=set(texts)|set('0123456789.,: /-%+?!')|set('QWERASDFZXCV')
for k,(file,em,ref) in enumerate(faces):
    font=ImageFont.truetype(str(f/file),size=em)
    valid=TTFont(f/file).getBestCmap()
    refbox=font.getbbox(ref,anchor='ls')
    center=(refbox[1]+refbox[3])/2
    if k==1: chars=sorted(set('折海云行御风手记设置歇风暂别云海？观摩结束潮归云海风止此间回溯终点在望海上印谱龙归沧海逐龙解印比翼同归双行'))
    elif k==5: chars=sorted(set('折海云行御风手记设置歇风暂别云海？观摩结束潮归云海风止此间回溯终点在望归潮之旅风暴竞速无尽长卷今日一卷海上印谱莲生鎏金驭鲲连云破阵千里朝夕纸鸢行者玄鲸极昼一二三九夜渡摘星龙归沧海逐龙解印比翼同归双行'))
    elif k%4==0: chars=sorted(wanted|set(chr(i) for i in range(32,127)))
    else: chars=[chr(i) for i in range(32,127)]
    for c in chars:
        if ord(c) not in valid:
            if ord(c)>=0x3000 and k==0: print('missing',c)
            continue
        xmin,ymin,xmax,ymax=font.getbbox(c,anchor='ls')
        w=xmax-xmin+4;bh=ymax-ymin+4
        if x+w+5>atlas.width:
            x=4;y+=h+3;h=0
        if y+bh+5>=atlas.height: raise ValueError('Atlas overflow')
        ink.text((x+2-xmin,y+2-ymin),c,font=font,fill=255,anchor='ls')
        lines.append(struct.pack('<6i4f',k*65536+ord(c),x,y,w,bh,em,xmin-2,ymin-2-center,font.getlength(c),0.0))
        x+=w+3;h=max(h,bh)
H=2**math.ceil(math.log2(y+h+4))
print('packed',len(lines), 'glyphs,',atlas.width,H)
raw=struct.pack('<iii',atlas.width,H,len(lines))+b''.join(lines)+atlas.crop((0,0,atlas.width,H)).tobytes()
(output/'Letters.atlas').write_bytes(raw)
