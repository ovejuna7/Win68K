"""Read only the supplied Mode 1 CD. No executable on the CD is run."""
from pathlib import Path
import struct
import re
import sys

def u32(b,i): return struct.unpack_from('<I',b,i)[0]

class Disc:
    def __init__(self,file):
        self.f=file
        self.sectors=file.seek(0,2)//2352
        header=self.read(16,2048)
        if header[:6]!=b'\1CD001': raise ValueError('Expected ISO 9660 on a Mode 1/2352 track')
        self.root=header[156:190]

    def read(self,sector,size):
        if size>4*1024*1024 or sector+(size+2047)//2048>self.sectors:
            raise ValueError('Extent outside source image')
        self.f.seek(sector*2352)
        buf=bytearray()
        while len(buf)<size:
            s=self.f.read(2352)
            if len(s)!=2352 or s[15]!=1: raise ValueError('Not Mode 1')
            buf.extend(s[16:2064])
        return buf[:size]

    def get(self,path):
        rec=self.root
        for name in ('WIN31/WIN31/'+path.upper()).split('/'):
            directory=self.read(u32(rec,2),u32(rec,10))
            i=0
            while i<len(directory):
                n=directory[i]
                if not n:
                    i+=2048-i%2048
                    continue
                rec=directory[i:i+n]
                i+=n
                if len(rec)<34: raise ValueError('Bad directory record')
                if rec[33:33+rec[32]].split(b';')[0].rstrip(b'.')==name.encode('ascii'):
                    break
            else: raise FileNotFoundError(path)
        return bytes(self.read(u32(rec,2),u32(rec,10)))

def bitmap(b):
    # Both BITMAPCOREHEADER and BITMAPINFOHEADER occur in the same deck.
    if b[:2]!=b'BM': raise ValueError('Missing DIB file header')
    off,hdr=u32(b,10),u32(b,14)
    if hdr==12: w,h,planes,bpp=struct.unpack_from('<HHHH',b,18)
    elif hdr==40 and not u32(b,30): w,h,planes,bpp=struct.unpack_from('<iiHH',b,18)
    else: raise ValueError('Unexpected DIB format')
    if planes!=1 or bpp not in (1,4) or not (1<=w<=1024 and 1<=h<=1024): raise ValueError('Invalid depth or dimensions')
    stride=(w*bpp+31)//32*4
    if off<14+hdr or off+h*stride>len(b): raise ValueError("Bitmap outside input")
    step=3 if hdr==12 else 4
    palette=[tuple(b[i:i+3][::-1]) for i in range(14+hdr,off,step)]
    return [[palette[(b[off+y*stride+x*bpp//8]>>(8-bpp-(x*bpp%8)))&((1<<bpp)-1)]
             for x in range(w)] for y in reversed(range(h))]

def monochrome(rows,face):
    # Dark edges keep the one-bit red suit pips readable. Use a light interior
    # for red and ordered two-by-two screens on the coloured illustrations.
    h,w=len(rows),len(rows[0])
    pixels=bytearray(((w+7)//8)*h)
    for y,row in enumerate(rows):
        for x,(r,g,b) in enumerate(row):
            if face and r>190 and g<60 and b<60:
                black=not (0<y<h-1 and 0<x<w-1 and all(
                    rows[yy][xx]==row[x] for xx,yy in ((x+1,y),(x-1,y),(x,y+1),(x,y-1))))
            else:
                black=(r*30+g*59+b*11)//100 < (32,160,224,96)[2*(y%2)+x%2]
            if black: pixels[y*((w+7)//8)+x//8]|=128>>(x%8)
    return pixels

def pack(cd):
    base='APPS/GAMES/SOL/'
    rc=cd.get(base+'MESSAGES/USA/CARDS.RC').decode('latin-1')
    refs=dict(re.findall(r'(\w+)\s+BITMAP[^\n]*?bmp\\(\w+\.dib)',rc,re.I))
    images={name:bitmap(cd.get(base+'BMP/'+file)) for name,file in refs.items()}
    faces=[s+r+'.DIB' for s in ['CL','DM','HT','SP'] for r in ['A','2','3','4','5','6','7','8','9','10','J','Q','K']]
    byname={file.upper():images[key] for key,file in refs.items()}
    cards=[byname[f] for f in faces]
    cards.extend(images['IDFACEDOWN'+str(i)] for i in (1,2,7,8,5,6,3,4,9,10,11,12))
    cards.extend(images[key] for key in ('IDGHOST','IDO','IDX'))
    atlas=bytearray()
    for i,c in enumerate(cards):
        if len(c)!=96 or len(c[0]) not in (71,72): raise ValueError('Bad card dimensions')
        atlas.extend(monochrome([row[:71] for row in c],i<52))
    print('Packed 52 faces, 12 backs and 3 pile markers from the supplied CD')
    return atlas,cd.get(base+'SOL.ICO')

if __name__=='__main__':
    # Generate a build-specific size and corruption check for the native module.
    out=Path(__file__).resolve().parents[1]/'out/se30'
    image=(out/'SOL.68K').read_bytes() if '--enabled' in sys.argv else b''
    sys.path.insert(0,str(Path(__file__).resolve().parent))
    from se30_layout import L,native_extent,sections
    if len(image)>L.NATIVE_FILE: raise ValueError('Solitaire exceeds file limit')
    resident=native_extent(out) if image else 0
    immutable=sections(out/'sol.elf',L.NATIVE)['.text'][1]-L.NATIVE if image else 0
    total=0
    for b in image: total=(total*33+b)&0xffffffff
    (out/'sol_image.h').write_text('#define SOL_BYTES %du\n#define SOL_SUM %du\n#define SOL_RESIDENT %du\n#define SOL_IMMUTABLE %du\n'%(len(image),total,resident,immutable))
