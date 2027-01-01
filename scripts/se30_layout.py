"""Read the same fixed SE/30 anchors as C, assembler and both linkers."""
import re
import struct
import sys
from pathlib import Path
from types import SimpleNamespace

ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'out/se30'
HEADER=ROOT/'src/core/se30_layout.h'

def require(ok,reason):
    if not ok:raise ValueError(reason)

def span(start,length,limit,alignment=1):
    require(0<=start<=limit<=0xffffffff and 0<=length<=limit-start and
            not start%alignment,'invalid extent or alignment')
    return start+length

def validate(m):
    require(all(type(n) is int and 0<n<=0xffffffff for n in vars(m).values()),'invalid layout integer')
    require(m.LAYOUT_VERSION==1 and m.SECTOR==512 and m.BOOT_BYTES==2*m.SECTOR and
            m.TRANSFER==124*m.SECTOR and m.FLOPPY==2880,'incompatible boot format')
    require(m.KERNEL==1<<20 and m.RESERVED==m.EXPANDED-(512<<10) and
            m.EXPANDED==4<<20 and m.ROM==8<<20,'hardware reservation')
    for k in ('KERNEL','SCENE','CACHE','STACK','STACK_GUARD','GUEST','PEER','GLOBALS',
              'NATIVE','DESKTOP','RESERVED','EXPANDED','LARGE_END','FULL_CACHE'):
        require(getattr(m,k)%m.SECTOR==0,'unaligned '+k)
    # Legacy probes address these fields directly. Reject drift in their ABI.
    require((m.TRACE,m.TRACE_USED,m.TRACE_SCENE,m.TRACE_DESKTOP,m.TRACE_RESERVED,
             m.TRACE_GUEST,m.TRACE_FULL_CACHE,m.TRACE_TASK,m.TRACE_GUEST_WORDS)==
            (0xf0000,68,69,76,77,78,79,80,86),'trace ABI')
    span(m.TRACE,m.TRACE_BYTES,m.KERNEL,4)
    span(m.TRACE_TASK*4,m.TRACE_GUEST_WORDS*4,m.TRACE_BYTES)
    span(m.KERNEL,m.TRANSFER,m.SCENE)
    span(m.SCENE,512*342,m.CACHE)
    require(m.CACHE_SLOTS==256,'cache index geometry')
    span(m.CACHE,m.CACHE_SLOTS*m.SECTOR,m.STACK)
    span(m.STACK,120<<10,m.STACK_GUARD)
    span(m.STACK_GUARD,8<<10,m.GUEST)
    span(m.GUEST,256<<10,m.PEER)
    span(m.PEER,256<<10,m.GLOBALS)
    span(m.GLOBALS,1<<20,m.NATIVE)
    require(m.NATIVE_FILE==128<<10,'native file format')
    span(m.NATIVE,m.NATIVE_FILE,m.DESKTOP)
    span(m.DESKTOP,m.SECTOR,m.RESERVED)
    span(m.EXPANDED,768<<10,m.LARGE_END)
    require(m.LARGE_END<=m.LARGE_BUFPTR<=m.LARGE_MIN_TOP<=m.ROM and
            m.LARGE_END<=m.FULL_CACHE,'expanded RAM reserve')
    span(m.FULL_CACHE,m.FLOPPY*m.SECTOR,m.CACHE_BUFPTR)
    require(m.CACHE_BUFPTR<=m.ROM,'cache overlaps ROM')
    require(m.MAP*m.SECTOR==m.BOOT_BYTES+m.TRANSFER and m.SLOTS<=65535 and
            m.SECTORS<=65536 and 67<=m.WRITE_RESERVE<m.SLOTS,'sparse fields')
    span(12,2*m.SLOTS,(m.BODY-m.MAP)*m.SECTOR)
    span(m.BODY,m.SLOTS,m.FLOPPY)
    require(m.DRIVER>=64 and m.HEADER-m.ART==64,'partition map and artwork')
    span(m.DRIVER,1+m.TRANSFER//m.SECTOR,m.ART)
    span(m.HEADER+1,(m.RESERVED-m.DESKTOP)//m.SECTOR,m.SYSTEM)
    require((m.HFS-m.SYSTEM,m.EXCHANGE-m.HFS,m.SECTORS-m.EXCHANGE)==
            (16384,4096,m.FLOPPY),'FAT/HFS partition geometry')

def read_layout():
    anchors={}
    for line in HEADER.read_text(encoding='ascii').splitlines():
        if line.startswith('#define SE30_'):
            match=re.fullmatch(r'#define SE30_(\w+) (0x[0-9a-f]+|[0-9]+)',line)
            require(match and match[1] not in anchors,'bad or repeated anchor '+line)
            anchors[match[1]]=int(match[2],0)
    m=SimpleNamespace(**anchors)
    validate(m)
    return m

L=read_layout()

def desktop_size(size):
    require(size>0 and size%L.SECTOR==0,'invalid desktop size')
    span(L.DESKTOP,size,L.RESERVED)
    span(L.HEADER+1,size//L.SECTOR,L.SYSTEM)

def sparse_count(count,reserve=True):
    require(0<count<=L.SLOTS-(L.WRITE_RESERVE if reserve else 0),'sparse sector budget')
    span(12,count*2,(L.BODY-L.MAP)*L.SECTOR)
    span(L.BODY,count,L.FLOPPY)

def checksum(data):
    result=0
    for c in data:result=(result*33+c)&0xffffffff
    return result

def sections(path,entry):
    """Read allocated sections, including NOLOAD BSS and alignment holes."""
    data=path.read_bytes()
    require(len(data)>=52 and data[:6]==b'\x7fELF\x01\x02','expected ELF32 BE')
    require(struct.unpack_from('>H',data,18)[0]==4 and
            struct.unpack_from('>I',data,24)[0]==entry,'unexpected CPU or entry')
    table=struct.unpack_from('>I',data,32)[0]
    stride,count,names=struct.unpack_from('>HHH',data,46)
    require(stride==40 and 0<names<count,'invalid section table')
    span(table,stride*count,len(data),4)
    raw=[struct.unpack_from('>10I',data,table+i*stride) for i in range(count)]
    off,n=raw[names][4:6]
    strings=data[off:span(off,n,len(data))]
    result={}
    for name,t,flags,addr,offset,size,_,_,align,_ in raw:
        if not flags&2 or not size:continue
        label=strings[name:strings.index(b'\0',name)].decode('ascii')
        require(label not in result and t in (1,8) and align and not align&(align-1),
                'invalid section '+label)
        end=span(addr,size,0xffffffff,align)
        result[label]=(addr,end,None if t==8 else data[offset:span(offset,size,len(data))])
    return result

def file_image(parts,start,limit):
    raw=bytearray()
    for a,b,data in sorted(parts):
        require(data is not None and start+len(raw)<=a<b<=limit,'file overlap or overflow')
        raw.extend(bytes(a-start-len(raw)))
        raw.extend(data)
    return bytes(raw)

def native_extent(out):
    parts=sections(out/'sol.elf',L.NATIVE)
    bss=parts.pop('.bss')
    require(parts['.text'][0]==L.NATIVE and bss[2] is None,'native section type')
    image=file_image(parts.values(),L.NATIVE,L.NATIVE+L.NATIVE_FILE)
    require(image==(out/'SOL.68K').read_bytes(),'stale native image')
    require(L.NATIVE+len(image)<=bss[0]<bss[1]<=L.DESKTOP,'native BSS exceeds slot')
    return bss[1]-L.NATIVE

def verify(out):
    parts=sections(out/'kernel.elf',L.KERNEL)
    desk=parts.pop('.desk')
    bss=parts.pop('.bss')
    require(bss[0]==L.GLOBALS and bss[1]<=L.NATIVE and bss[2] is None,'kernel BSS')
    core=file_image(parts.values(),L.KERNEL,L.KERNEL+L.TRANSFER-4)
    require(core==(out/'kernel.bin').read_bytes(),'kernel file mismatch')
    desktop=(out/'desktop.bin').read_bytes()
    desktop_size(len(desktop))
    require(desk[0]==L.DESKTOP and desk[2]==desktop,'desktop ELF mismatch')
    link=(out/'kernel.map').read_text(errors='replace')
    for name,addr in (('__desk',desk[0]),('__desk_end',desk[1]),('__zero',bss[0]),
                      ('__end',bss[1]),('__kernel_file_end',L.KERNEL+len(core))):
        hits=re.findall(r'^\s*0x([0-9a-f]+)\s+'+name+r' = \.',link,re.M)
        require(len(hits)==1 and int(hits[0],16)==addr,'stale linker map '+name)
    native=native_extent(out)
    image=(out/'SOL.68K').read_bytes()
    require((out/'sol_image.h').read_text().splitlines()==[
        f'#define SOL_BYTES {len(image)}u',f'#define SOL_SUM {checksum(image)}u',
        f'#define SOL_RESIDENT {native}u',
        f"#define SOL_IMMUTABLE {sections(out/'sol.elf',L.NATIVE)['.text'][1]-L.NATIVE}u"],'stale native metadata')
    hd=(out/'Win68K.hd').read_bytes()
    require(len(hd)==L.SECTORS*512,'disk size')
    hdr=L.HEADER*512
    require(struct.unpack_from('>4sII',hd,hdr)==(b'DSK1',len(desktop),checksum(desktop)) and
            hd[hdr+512:hdr+512+len(desktop)]==desktop,'wrong on-disk desktop')
    boot=(out/'Win68K-SE30.dsk').read_bytes()
    payload=boot[L.BOOT_BYTES:L.MAP*512]
    require(len(boot)==L.FLOPPY*512 and boot[:L.BOOT_BYTES]==(out/'boot.bin').read_bytes()
            and payload.startswith(core) and not sum(n for n, in struct.iter_unpack('>I',payload))&0xffffffff,
            'kernel transfer mismatch')
    driver=(out/'hdboot.bin').read_bytes()+payload
    require(hd[L.DRIVER*512:L.DRIVER*512+len(driver)]==driver,'SCSI driver mismatch')
    sparse=bytearray(hd)
    sparse[L.DRIVER*512:L.DRIVER*512+len(driver)]=bytes(len(driver))
    for name,loader in [('Desktop',boot[:L.BOOT_BYTES].replace(b'W68A',b'W68F')),
                        ('External',(out/'external.bin').read_bytes())]:
        disk=(out/f'Win68K-{name}.dsk').read_bytes()
        require(len(disk)==L.FLOPPY*512 and disk[:L.MAP*512]==loader+payload,'boot mismatch')
        require(unpack(disk)==sparse,'sparse data mismatch')
    used=struct.unpack_from('>I',disk,L.MAP*512+4)[0]
    for label,n,limit in [('kernel bytes',len(core),L.TRANSFER-4),('BSS bytes',bss[1]-bss[0],L.NATIVE-L.GLOBALS),
                          ('native file bytes',len(image),L.NATIVE_FILE),('native resident bytes',native,L.DESKTOP-L.NATIVE),
                          ('desktop bytes',len(desktop),L.RESERVED-L.DESKTOP),
                          ('driver partition span in sectors',L.HEADER+1+len(desktop)//512-L.DRIVER,L.SYSTEM-L.DRIVER),
                          ('floppy sectors',L.BODY+used,L.FLOPPY),('sparse slots',used,L.SLOTS)]:
        print(f'{label}  {n}/{limit}   remaining {limit-n}')
    print('PASS ELF, native extent, both floppy ports, SCSI and sparse map. Writable reserve',L.WRITE_RESERVE)

def unpack(disk):
    require(len(disk)==L.FLOPPY*512,'floppy size')
    magic,n,total=struct.unpack_from('>4sII',disk,L.MAP*512)
    require(magic==b'W6R1','sparse header')
    sparse_count(n)
    sectors=struct.unpack_from(f'>{n}H',disk,L.MAP*512+12)
    require(list(sectors)==sorted(set(sectors)) and sectors[-1]<L.SECTORS,'sparse order or range')
    data=disk[L.BODY*512:(L.BODY+n)*512]
    require(checksum(data)==total,'sparse checksum')
    result=bytearray(L.SECTORS*512)
    for i,s in enumerate(sectors):result[s*512:(s+1)*512]=data[i*512:(i+1)*512]
    return result

if __name__=='__main__':
    if sys.argv[1:]==['--verify']:verify(OUT)
    elif sys.argv[1:]!=['--check']:raise SystemExit('Expected --check or --verify')
