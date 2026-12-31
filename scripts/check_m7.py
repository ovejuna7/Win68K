"""Check the actual media and audio in a completed disposable macse30 run."""
from array import array
from hashlib import sha256
from pathlib import Path
import struct
import wave

root = Path(__file__).resolve().parents[1]
image = Path('M7.dsk').read_bytes()
assert len(image)==1474560 and image[512:5120]==image[5120:9728]
seen = set()
for off in range(19*512,33*512,32):
    if not image[off]:
        break
    name = '.'.join(image[i:j].decode().strip() for i,j in ((off,off+8),(off+8,off+11)))
    k, size = struct.unpack_from('<HI',image,off+26)
    data = bytearray()
    while k<4088:
        assert 2<=k<2849 and k not in seen
        seen.add(k)
        data.extend(image[(31+k)*512:(32+k)*512])
        k = struct.unpack_from('<H',image,512+k*3//2)[0] >> ((k&1)*4) & 4095
    assert len(data)-512<size<=len(data)
    data=data[:size]
    assert data==(root/'out/m7'/name).read_bytes()
    if name in ('HELLO.COM','CGTRIS.EXE'):
        assert data==(root/'local/m7'/name).read_bytes()
    if name=='CLICK.EXE':
        assert data==(root/'out/win16/click.exe').read_bytes()
    if name in ('CLICK.EXE','CHECK.COM','HELLO.COM','READ.EXE','CGTRIS.EXE','DEVICE.COM'):
        print('POST',sha256(data).hexdigest(),name)

# One channel on the Mac speaker route. The boot chime and drive noises are
# outside the tone test. Require a sustained pitch and silence after it.
with wave.open('se30.wav','rb') as f:
    assert f.getsampwidth()==2
    rate, channels = f.getframerate(), f.getnchannels()
    tones = []
    quiet = 0
    for i in range(f.getnframes()//rate):
        left = array('h', f.readframes(rate))[::channels]
        if max(left)-min(left)<64:
            quiet+=1
        else:
            quiet=0
            crossings=sum(a<=0<b for a,b in zip(left,left[1:]))
            if 435<=crossings<=445:
                tones.append((i,crossings))
    assert tones and quiet>=1, (tones,quiet)
    print("PASS ASC WAV (second, Hz)", tones, "trailing quiet seconds",quiet)
def piece(name):
    data=Path(name+'.bin').read_bytes()
    border=bytearray()
    blocks=[]
    for y in range(200):
        start=(y&1)*8192+y//2*80
        border.extend(data[start+30:start+32]+data[start+52:start+54])
        if 8<=y<168 and not y%8:
            for i in range(32,52,2):
                if data[start+i:start+i+2]==b'\xff\xff':
                    blocks.append((i//2,y//8))
    # Captured from the independent PC using scripts/m7_pc.py. The
    # falling piece is excluded because PC and Mac run at different rates.
    assert sha256(border).hexdigest()=='b57a9b6553ca6ea7d7990dfa8d3f10434b342416398ed0eae094d0b0f7b425df'
    assert len(blocks)==4,(name,blocks)
    return blocks
a,b,c=map(piece,('game','moved','later'))
print('PC border matched, piece cells',a,b,c)
assert all(bx==ax-1 and cx==bx and cy>by for (ax,ay),(bx,by),(cx,cy) in zip(a,b,c))
for shot in ('independent' ,'com','mz','game','input','moved','later','relaunch','text','tone',
             'palette','wide','page0','page1','returned'):
    frame=Path('snap',shot+'.png').read_bytes()
    assert frame.startswith(b'\x89PNG') and struct.unpack_from('>II',frame,16)==(512,342)
    print('FRAME',sha256(frame).hexdigest(),shot)
