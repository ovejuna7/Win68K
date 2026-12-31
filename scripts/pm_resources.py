"""Pack original desktop art by default. Owner media requires an explicit argument."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from sol_media import Disc,pack,bitmap,monochrome
from struct import unpack_from
ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'out/se30'
def u16(b,i): return unpack_from('<H',b,i)[0]
def u32(b,i): return unpack_from('<I',b,i)[0]

def font(data):
    # Version 2 raster glyphs are stored by vertical strips, MSB first.
    if len(data)<118 or u16(data,0)!=0x200 or data[95]>32 or data[96]<126:
        raise ValueError('Expected ASCII raster font')
    h=u16(data,88)
    result=bytearray()
    for c in range(32,128):
        w,p=unpack_from('<HH',data,118+(c-data[95])*4)
        if not (1<=w<=16 and 1<=h<=16 and p+((w+7)//8)*h<=len(data)):
            raise ValueError('Invalid glyph bounds')
        result.append(w)
        for y in range(16):
            result.extend((data[p+y] if y<h else 0,data[p+h+y] if y<h and w>8 else 0))
    return result

def icon(data):
    for i in range(data[4]):
        pos=u32(data,18+i*16)
        if u32(data,pos+4)==32 and u16(data,pos+14)==1:
            assert data[pos+40:pos+48]==bytes.fromhex('00000000ffffff00')
            pos+=48
            return b''.join(data[pos+128*k+4*y:pos+128*k+4*y+4]
                            for k in (1,0) for y in reversed(range(32)))
    raise ValueError('Missing monochrome icon')

def button(data):
    assert data[:2]==b'BM' and u32(data,14)==12 and u16(data,20)==16
    w=u16(data,18)
    stride=(w+31)//32*4
    p=u32(data,10)
    return b''.join(data[p+stride*y:p+stride*y+stride].ljust(8,b'\xff') for y in reversed(range(16)))

def splash(b):
    # Decode Hercules RLE4 at native resolution. Only the empty margins are cropped.
    assert unpack_from('<iiHHI',b,18)==(720,348,1,4,2)
    buf=bytearray([255])*21888
    x,y,p=0,347,u32(b,10)
    while p<len(b):
        n,t=b[p:p+2]; p+=2
        if n==0 and t==1: break
        if n==0 and t==0:
            x=0; y-=1
            continue
        if n==0 and t==2:
            x+=b[p]; y-=b[p+1]; p+=2
            continue
        for i in range(n or t):
            packed=t if n else b[p+i//2]
            color=(packed>>(0 if i%2 else 4))&15
            if sum(b[54+4*color:57+4*color])>382:
                col,row=x-101,y-3
                assert 0<=col<512 and 0<=row<342
                buf[row*64+col//8]&=~(128>>(col%8))
            x+=1
        if not n: p+=((t+3)//4)*2
    return buf

def source_pack(cd):
    """Explicit private resource-only import. No API definitions or program code."""
    graphics=bytearray()
    rows=bitmap(cd.get('CORE/SHELL/WINFILE/BITMAP.BMP'))
    assert len(rows)==46 and len(rows[0])==208
    graphics.extend(monochrome([[(255,255,255) if c==(0,0,255) else c for c in row] for row in rows],False))
    graphics.extend(font(cd.get('CORE/FONTS/FIXED/VGA/VGAFIX.FNT')))
    for name in ('BACK','SQRT','REC','X2','PI'):
        graphics.extend(monochrome(bitmap(cd.get('APPS/CALC/'+name+'.BMP')),False))
    assert len(graphics)==26*46+96*33+5*24

    packed=bytearray(64*512)
    assets={}
    for folder,names in [
        ('CORE/FONTS/SYSTEM/VGA','VGASYS.FNT'),('CORE/FONTS/SSERIF','HELVE08.FNT'),
        ('CORE/SHELL/PROGMAN','MSDOS.ICO PMITEM.ICO PMGROUP.ICO PROGMAN.ICO'),
        ('CORE/SHELL/CPL','CPL.ICO'),('CORE/SHELL/CONTROL','MOUSE.ICO'),
        ('CORE/SHELL/WINFILE','WINFILE.ICO'),('APPS/NOTEPAD','NOTEPAD.ICO'),
        ('DRIVERS/DISPLAY/1PLANE/RC_MED','MIN.BMP MAX.BMP RESTORE.BMP SYSMENU.BMP NORMAL.CUR'),
        ('CORE/WINOLDAP/SETUP/LOGO','HERCLOGO.RLE')]:
        for name in names.split(): assets[name]=cd.get(folder+'/'+name)
    r=bytearray(b'PM31'+bytes(12))
    for name in ('VGASYS','HELVE08'): r.extend(font(assets[name+'.FNT']))
    for name in ('WINFILE','CPL','MSDOS','NOTEPAD','PMITEM','PMGROUP','PROGMAN','MOUSE'):
        r.extend(icon(assets[name+'.ICO']))
    for name in ('MIN','MAX','RESTORE','SYSMENU'):
        r.extend(button(assets[name+'.BMP']))
    r.extend(icon(assets['NORMAL.CUR']))
    assert len(r)==9168
    cards,sol_icon=pack(cd)
    r.extend(icon(sol_icon))
    r.extend(icon(cd.get('APPS/CALC/CALC.ICO')))
    packed[:len(r)]=r
    packed[20*512:20*512+21888]=splash(assets['HERCLOGO.RLE'])
    return packed, graphics, cards


def build(source=None):
    from desktop_art import resources
    if source is not None and not (ROOT.name.startswith('private-') and ROOT.parent.name=='out'):
        raise ValueError('Use Win68K.cmd build-private to keep private resources isolated')
    if source is None:
        pm, desk, cards = resources()
        print('Building original Win68K monochrome resources')
    elif source.is_file() and source.suffix.lower() == '.bin':
        with source.open('rb') as f:
            pm, desk, cards = source_pack(Disc(f))
        pm[4] = 1
    else:
        from retail_art import overlay
        pm, desk, cards = overlay(source, resources())
    for name, data, size in [('pm.bin',pm,32768),('desk-art.bin',desk,4484),('cards.bin',cards,57888)]:
        if len(data)!=size:
            raise ValueError(f'{name} size {len(data)} vs {size}')
        (OUT/name).write_bytes(data)


if __name__=='__main__':
    import argparse
    parser=argparse.ArgumentParser()
    parser.add_argument('--private-art',type=Path)
    build(parser.parse_args().private_art)
