from pathlib import Path
import os, subprocess
from PIL import Image, ImageDraw, ImageFont
os.chdir(Path(__file__).parent)
tools = Path('D:/keil5/C51/BIN')
labels = '自由弹奏 曲目练习 录制回放 记忆挑战 自动演奏 新手跟练 进阶挑战 低中高 小星星 土耳其 曲目三 曲目四 曲目五 曲目六 曲目七 曲目八 播放 录制 删除 返回 空 暂停 得分 完成 保存 失败 确认 关 音 简易电子琴 错误 漏音 完美 良好 合格 速度 准备 纪录 曲目九'.split()
chars = ''.join(dict.fromkeys('0123456789#-:>/% SABCDF'+''.join(labels)))
font = ImageFont.truetype('C:/Windows/Fonts/msyh.ttc',12)
def glyph(c):
    im=Image.new('L',(12,16))
    d=ImageDraw.Draw(im)
    x,y,r,b=d.textbbox((0,0),c,font=font)
    d.text(((12-r-x)//2,(16-b-y)//2),c,font=font,fill=255)
    return [sum((im.getpixel((i,j+k))>=95)<<k for k in range(8)) for j in (0,8) for i in range(12)]
def array(name,values,kind='unsigned char'):
    return kind+' code '+name+'[]={'+','.join(map(str,values))+'};'
from songs import songs
import binascii
offsets=[0]
assets=bytearray()
for i,notes in enumerate(songs):
    assert 0<len(notes)<200
    print(labels[8+i if i<8 else 38],len(notes),sum(d for n,d in notes)/100)
    for n,d in notes:
        assets.extend([n,d])
    offsets.append(offsets[-1]+len(notes))
font_start=len(assets)
# Keep numbers and HUD symbols in flash. Move Chinese bitmaps into asset area.
local_count=32
for c in chars[local_count:]:
    assets.extend(glyph(c))
assert len(assets)<=4096
assets.extend(bytes([255])*(4096-len(assets)))
Path('assets.bin').write_bytes(assets)
checksum=binascii.crc_hqx(assets,65535)
print('font',font_start,len(chars),'CRC',hex(checksum))
with open('tables.h','w') as f:
    print('#define LOCAL_COUNT',local_count,file=f)
    print('unsigned char code glyphs[][24]={',file=f)
    for c in chars[:local_count]:print('{'+','.join(map(str,glyph(c)))+'},',file=f)
    print('};',file=f)
    print('unsigned char code labels[][6]={',file=f)
    for word in labels:print('{'+','.join(str(chars.index(c)+1) for c in word)+'},',file=f)
    print('};',file=f)
    print(array('hz',[round(440*2**((i-21)/12)) for i in range(36)],'unsigned int'),file=f)
    print(array('reloads',[65536-round(460800/(440*2**((i-21)/12))) for i in range(36)],'unsigned int'),file=f)
    print('#define FONT_BASE',hex(0x2600+font_start),file=f)
    print('#define ASSET_CRC',hex(checksum),file=f)
    print(array('offsets',offsets,'unsigned int'),file=f)
def run(exe,*args):
    p=subprocess.run([str(tools/(exe+'.exe')),*args],capture_output=True)
    print(p.stdout.decode('gbk',errors='replace')[-550:])
    if p.returncode:raise SystemExit(1)
for target in ('piano2',):
    run('C51','main.c','INCDIR(D:/keil5/C51/INC/Atmel;D:/keil5/C51/INC)','OPTIMIZE(9,SIZE)','DEFINE('+target.upper()+')')
    run('BL51','main.obj','TO',target,'RAMSIZE(256)')
    run('OH51',target)
    for line in Path(target+'.hex').read_text().splitlines():
        rec=bytes.fromhex(line[1:])
        assert sum(rec)%256==0 and int.from_bytes(rec[1:3],'big')+rec[0]<=8192
