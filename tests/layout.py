"""Negative and boundary tests for the SE/30 fixed image layout. No emulator."""
from pathlib import Path
from types import SimpleNamespace
import shutil
import struct
import subprocess
import sys
import tempfile

root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'scripts'))
from se30_layout import (L,OUT,require,span,desktop_size,validate,verify,
                         sparse_count,unpack,checksum)
from se30_image import build

def rejects(fn,*args):
    try: fn(*args)
    except ValueError:return
    raise ValueError(f'{fn.__name__} accepted invalid input')

def link_limits(temp):
    tools=root/'local/tools/gcc/m68k-elf/bin'
    def invoke(command,*args):
        return subprocess.run([tools/f'm68k-elf-{command}.exe',*args],cwd=temp,
                              stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
    # Test the literal linker scripts actually used for this build. Ensure a
    # changed header cannot be tested against stale preprocessor output.
    for script in ('src/sol/module.ld','src/platform/se30/kernel.ld'):
        name=Path(script).name
        run=invoke('gcc','-E','-P','-x','c','-I'+str(root/'src/core'),root/script)
        require(run.returncode==0 and run.stdout== (OUT/name).read_text(),'stale '+name)
    def link(name,text,reason=''):
        source=temp/'fixture.S'
        source.write_text(text)
        obj='fixture.o'
        run=invoke('gcc','-m68030','-c',source,'-o',obj)
        require(run.returncode==0,run.stdout)
        run=invoke('ld','-T',OUT/name,obj,'-o','fixture.elf')
        require((not reason and not run.returncode) or
                (bool(reason) and run.returncode and reason in run.stdout),run.stdout)
    def module(file,memory,reason=''):
        link('module.ld',f'.global sol_main\n.text\nsol_main:\n.space {file}\n.bss\n.space {memory-file}\n',reason)
    module(L.NATIVE_FILE,L.DESKTOP-L.NATIVE)
    module(L.NATIVE_FILE+1,L.DESKTOP-L.NATIVE,'image exceeds')
    module(L.NATIVE_FILE,L.DESKTOP-L.NATIVE+1,'data exceeds')
    sizes=[L.TRANSFER-4,L.NATIVE-L.GLOBALS,L.RESERVED-L.DESKTOP]
    def kernel(t,b,d,reason=''):
        link('kernel.ld',f'.global _start\n.text\n_start:\n.space {t}\n.bss\n.space {b}\n.section .deskart,"a"\n.space {d}\n',reason)
    kernel(*sizes)
    for i,reason in enumerate(('kernel exceeds','globals overlap','desktop extension too large')):
        over=sizes[:];over[i]+=1
        kernel(*over,reason)
    print('PASS native file, resident, kernel, BSS and desktop linker boundaries')

def check():
    validate(L)
    for key,bad in [('DESKTOP',L.DESKTOP+1),('DESKTOP',L.NATIVE+512),
                    ('TRANSFER',L.TRANSFER+4),('STACK',L.STACK-512),
                    ('PEER',L.GUEST),('WRITE_RESERVE',66),('TRACE_BYTES',663),('TRACE_TASK',81),('LARGE_MIN_TOP',L.LARGE_END),('GLOBALS',L.PEER),('NATIVE',L.GLOBALS),
                    ('RESERVED',L.EXPANDED),('SECTORS',65537),('SLOTS',1024),
                    ('DESKTOP',0x100000000),('EXCHANGE',L.HFS)]:
        rejects(validate,SimpleNamespace(**{**vars(L),key:bad}))
    span(0xfffffffc,3,0xffffffff,4)
    rejects(span,0xfffffffc,4,0xffffffff,4)
    rejects(span,3,0,7,4)
    rejects(span,0,-1,512)
    for n in (0,L.RESERVED-L.DESKTOP-1,L.RESERVED-L.DESKTOP+1,L.RESERVED-L.DESKTOP+512):
        rejects(desktop_size,n)
    desktop_size(L.RESERVED-L.DESKTOP)
    sparse_count(L.SLOTS-L.WRITE_RESERVE)
    rejects(sparse_count,L.SLOTS-L.WRITE_RESERVE+1)
    sparse_count(L.SLOTS,False)
    rejects(sparse_count,L.SLOTS+1,False)
    boot=(OUT/'boot.bin').read_bytes()
    full=(OUT/'kernel.bin').read_bytes().ljust(L.TRANSFER-4,b'\0')
    build(boot,full)
    rejects(build,boot,full+b'1')
    rejects(build,boot[:-1],full)
    disk=(OUT/'Win68K-Desktop.dsk').read_bytes()
    unpack(disk)
    rejects(unpack,disk[:-1])
    offset=L.MAP*512
    n=struct.unpack_from('>I',disk,offset+4)[0]
    for index,value in [(0,0),(4,0),(4,L.SLOTS+1),(12,L.SECTORS),(14,0)]:
        bad=bytearray(disk)
        struct.pack_into('>I' if index<12 else '>H',bad,offset+index,value)
        rejects(unpack,bad)
    bad=bytearray(disk);bad[L.BODY*512]^=1;rejects(unpack,bad)
    # The maxima are conditional. A dense desktop plus the actual native
    # file fits in the slot array but cannot preserve writable storage.
    def populated(name):
        b=(OUT/name).read_bytes()
        return sum(any(b[i:i+512]) for i in range(0,len(b),512))
    dense_desk=n-populated('desktop.bin')+(L.RESERVED-L.DESKTOP)//512
    dense_native=n-populated('SOL.68K')+L.NATIVE_FILE//512
    sparse_count(dense_desk,False);rejects(sparse_count,dense_desk)
    sparse_count(dense_native)
    both=dense_desk+dense_native-n
    rejects(sparse_count,both,False)
    print('PASS malformed maps, wraparound, sector and transfer boundaries')
    print('Sparse slots used, desktop maximum, file maximum, combined unsupported',n,dense_desk,dense_native,both)
    with tempfile.TemporaryDirectory(dir=OUT.parent) as folder:
        temp=Path(folder)
        link_limits(temp)
        for name in ('kernel.elf','sol.elf','kernel.map','kernel.bin','desktop.bin','sol_image.h',
                     'SOL.68K','Win68K.hd','Win68K-Desktop.dsk','Win68K-External.dsk','Win68K-SE30.dsk',
                     'hdboot.bin','boot.bin','external.bin'):
            shutil.copyfile(OUT/name,temp/name)
        verify(temp)
        for name in ('kernel.map','sol_image.h','SOL.68K','kernel.bin','desktop.bin',
                     'Win68K.hd','Win68K-External.dsk','Win68K-Desktop.dsk','kernel.elf','sol.elf'):
            path=temp/name
            original=path.read_bytes()
            path.write_bytes(original[:len(original)//2] if name.endswith('.elf') else original[:1])
            rejects(verify,temp)
            path.write_bytes(original)
        print('PASS stale map, interrupted output, image identity and ELF rejection')

def pressure():
    """Fill unreferenced driver partition padding. Never modify a boot image in place."""
    image=bytearray((OUT/'Win68K-Desktop.dsk').read_bytes())
    data=unpack(image)
    offset=L.MAP*512
    count=struct.unpack_from('>I',image,offset+4)[0]
    ids=set(struct.unpack_from(f'>{count}H',image,offset+12))
    target=L.SLOTS-L.WRITE_RESERVE
    for s in range(L.HEADER+1+(L.RESERVED-L.DESKTOP)//512,L.SYSTEM):
        if len(ids)==target: break
        if s not in ids:
            ids.add(s)
            data[s*512:(s+1)*512]=bytes([0xa5])*512
    require(len(ids)==target,'not enough padding for reserve test')
    body=b''.join(data[i*512:(i+1)*512] for i in sorted(ids))
    struct.pack_into(f'>4sII{target}H',image,offset,b'W6R1',target,checksum(body),*sorted(ids))
    image[L.BODY*512:L.BODY*512+len(body)]=body
    require(unpack(image)==data,'pressure fixture mismatch')
    dest=Path(tempfile.mkdtemp(dir=OUT.parent,prefix='pressure-'))
    shutil.copyfile(OUT/'kernel.elf',dest/'kernel.elf')
    (dest/'Win68K-Desktop.dsk').write_bytes(image)
    print(dest/'Win68K-Desktop.dsk')

if __name__=='__main__':
    if sys.argv[1:]==['--pressure']: pressure()
    elif len(sys.argv)==1: check()
    else: raise SystemExit('Only --pressure is supported')

