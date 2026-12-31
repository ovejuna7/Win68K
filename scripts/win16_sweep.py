"""Run the installed Watcom NE corpus to its first wait or fault on the
host interpreter. Test one renamed file at a time on a synthetic FAT12 disk.
No native dispatch. The private report records content hashes and registers.
"""
import hashlib, struct, subprocess, tempfile, sys
from pathlib import Path

root=Path(__file__).resolve().parents[1]

def media(source):
    boot=(root/'out/m7/M7.dsk').read_bytes()[:512]
    image=bytearray(1474560)
    image[:512]=boot
    image[512:515]=b'\xf0\xff\xff'
    count=(len(source)+511)//512
    if not 0<count<=2847: raise ValueError('Does not fit')
    for n in range(2,count+2):
        offset=512+3*n//2
        value=n+1 if n<count+1 else 4095
        prior=struct.unpack_from('<H',image,offset)[0]
        value=((value<<4)|(prior&15)) if n&1 else ((prior&61440)|value)
        struct.pack_into('<H',image,offset,value)
    image[5120:9728]=image[512:5120]
    struct.pack_into('<11sB14xHI',image,19*512,b'FOREIGN EXE',32,2,len(source))
    image[33*512:33*512+len(source)]=source
    if image[33*512:33*512+len(source)]!=source: raise ValueError('Packing failure')
    return image

def sweep():
    directory=root/'local/tools/watcom/binw'
    runner=root/'out/host/Release/trials.exe'
    with tempfile.TemporaryDirectory(dir=root/'out/m82') as d:
        disk=Path(d)/'corpus.dsk'
        for path in sorted(directory.glob('*.exe'),key=lambda p:p.stat().st_size):
            raw=path.read_bytes()
            if raw[:2]!=b'MZ' or len(raw)<64: continue
            off=int.from_bytes(raw[60:64],'little')
            if raw[off:off+2]!=b'NE' or off+55>len(raw) or raw[off+54]!=2: continue
            image=media(raw)
            disk.write_bytes(image)
            print(path.name,len(raw),hashlib.sha256(raw).hexdigest(),flush=True)
            options=['--expanded'] if '--expanded' in sys.argv else []
            run=subprocess.run([runner,disk,*options,'foreign.exe'],cwd=d,capture_output=True,timeout=20,check=True)
            print(run.stdout.decode('latin1').splitlines()[-1],flush=True)
            if disk.read_bytes()!=image or path.read_bytes()!=raw: raise ValueError(path)
if __name__=='__main__':
    sweep()
