"""Build new test volumes from scratch. Never modify a supplied disk."""
import hashlib
import struct
from pathlib import Path
import sys
OUT=Path(__file__).resolve().parents[1]/"out/se30"
sys.path.insert(0, str(OUT.parents[1]/'local/tools/python'))
from machfs import Volume, File, Folder
from macresources import Resource, make_file

def fat(sectors):
    wide=sectors==16384
    spc=2 if wide or sectors==1440 else 1
    nf=32 if wide else 3 if sectors==1440 else 9
    roots=512 if wide else 112 if sectors==1440 else 224
    media=248 if wide else 249 if sectors==1440 else 240
    buf=bytearray(sectors*512)
    label=b'WIN68K     ' if wide else b'DOS DEMO   '
    struct.pack_into('<3s8sHBHBHHBHHHIIBBBI11s8s',buf,0,b'\xeb\x3c\x90',b'WIN68K  ',512,
        spc,1,2,roots,sectors,media,nf,9 if sectors==1440 else 18,2,
        2048 if wide else 0,0,128 if wide else 0,0,41,0x574b0000+sectors,label,
        b'FAT16   ' if wide else b'FAT12   ')
    buf[510:512]=b'\x55\xaa'
    table=bytearray(nf*512)
    table[:3]=bytes([media,255,255])
    if wide: table[3]=255
    def link(k,n):
        if wide: struct.pack_into('<H',table,k*2,n)
        else:
            off=k+k//2
            if k&1: table[off:off+2]=bytes([(table[off]&15)|((n&15)<<4),n>>4])
            else: table[off:off+2]=bytes([n&255,(table[off+1]&240)|(n>>8)])
    root=(1+nf*2)*512
    size=512*spc
    base=root+roots*32
    def addr(k): return base+(k-2)*size
    def entry(offset,name,k,length,attr):
        stem,_,ext=name.partition('.' if name not in ('.','..') else '/')
        struct.pack_into('<8s3sB12xHHI',buf,offset,stem.encode().ljust(8),ext.encode().ljust(3),attr,0x5d21,k,length)
    def put(offset,name,k,data):
        entry(offset,name,k,len(data),32)
        while data:
            chunk,data=data[:size],data[size:]
            buf[addr(k):addr(k)+len(chunk)]=chunk
            link(k,k+2 if data else 65535 if wide else 4095)
            k+=2
    entry(root,'DOCUMENT',2,0,16)
    link(2,65535 if wide else 4095)
    entry(addr(2),'.',2,0,16)
    entry(addr(2)+32,'..',0,0,16)
    put(addr(2)+64,'NOTES.TXT',3,b'MEETING NOTES\r\nTEST THE WIN68K DESKTOP ON THE SE/30.\r\n')
    put(root+32,'README.TXT',4,b'Welcome to Win68K on the Macintosh SE/30.\r\n\r\n'
        b'Open the MS-DOS Prompt and type DRIVES for a disk map.\r\n'
        b'Type EXIT to return to Program Manager.\r\n'
        b'On compact keyboards, Command-period works like Esc.\r\n' if wide else
        b'This volume uses FAT12. Type DRIVES for the disk map.\r\n')
    put(root+64,'SAMPLE.TXT',6,b'WIN68K DISK TEST - ONE FILE SPANS NONCONTIGUOUS CLUSTERS.\r\n'*37)
    if wide:
        put(root+96,'AUTOEXEC.BAT',5,b'REM DOS68K EXAMPLE ONLY\r\n')
        put(root+128,'WELCOME.TXT',7,b'Type FILES for File Manager or EXIT for Program Manager.\r\n')
        notice=(OUT.parents[1]/'src/winfile/LICENSE').read_bytes()
        put(root+160,'WINFILE.LIC',9,notice)
        # Reserve two banks for each settings file. Both stay allocated and
        # the directory sector selects the last complete version.
        entry(root+192,'WINDOWS',48,0,16)
        link(48,65535)
        entry(addr(48),'.',48,0,16)
        entry(addr(48)+32,'..',0,0,16)
        for bank in range(2):
            for slot,name in enumerate(('PROGMAN.INI','MAIN.GRP','ACCESSOR.GRP',
                                        'GAMES.GRP','STARTUP.GRP','GROUP5.GRP','GROUP6.GRP')):
                start=49+19*bank+(3*slot-2 if slot else 0)
                count=3 if slot else 1
                for i in range(count): link(start+i,start+i+1 if i+1<count else 65535)
                entry(addr(48)+32*(2+slot+bank*7),name if not bank else 'PM%d.BAK'%slot,
                      start,count*size,34)
        put(addr(48)+512,'SOL.68K',88,(OUT/'SOL.68K').read_bytes())
        # SOL.68K uses even clusters from 88. Keep the Win16 probe on odd ones.
        click=(OUT.parent/'win16/click.exe').read_bytes()
        if hashlib.sha256(click).hexdigest()!='2c1a65218a9e5ecd326da309de001716b958361b2b8849bd6bbaf1487d101db1':
            raise ValueError("Expected the original Win16 CLICK.EXE")
        put(addr(48)+544,
            'CLICK.EXE',89,click)
    else: put(root+96,'FLOPPY.TXT',5,b'HELLO FROM THE FLOPPY DRIVE.\r\n')
    for i in range(2): buf[512+i*len(table):512+(i+1)*len(table)]=table
    return buf

def hfs():
    v=Volume()
    v.name='Macintosh'
    v['Letters']=Folder()
    f=File()
    f.type,f.creator=b'TEXT',b'ttxt'
    f.data=b'MACINTOSH NOTE WITH A RESOURCE FORK.\r'
    f.rsrc=make_file([Resource(b'STR ',128,data=b'\x05Hello')])
    v['MACNOTE.TXT']=f
    g=File()
    g.type,g.creator=b'TEXT',b'ttxt'
    g.data=b'MACINTOSH LETTER\r'
    v['Letters','MAIL.TXT']=g
    return v.write(size=4096*512,bootable=False,desktopdb=False)

def hard(payload,hfs_image):
    if len(hfs_image)%512 or hfs_image[1024:1026]!=b'BD':
        raise ValueError('Expected a raw HFS volume')
    scratch=18432+len(hfs_image)//512
    count=scratch+2880
    disk=bytearray(count*512)
    def part(i,start,n,name,kind):
        struct.pack_into('>2s2xIII32s32sIII',disk,i*512,b'PM',5,start,n,name,kind,0,n,0x37)
    part(1,1,63,b'Apple',b'Apple_partition_map')
    part(2,64,1984,b'Win68K',b'Apple_Driver')
    part(3,2048,16384,b'DOS68K',b'DOS_FAT_16')
    part(4,18432,scratch-18432,b'Macintosh',b'Apple_HFS')
    part(5,scratch,2880,b'Exchange',b'DOS_FAT_12')
    code=(OUT/'hdboot.bin').read_bytes()+payload
    assert len(code)==125*512
    struct.pack_into('>2sHI8xHIHH',disk,0,b'ER',512,count,1,64,len(code)//512,1)
    disk[32768:32768+len(code)]=code
    disk[256*512:320*512]=(OUT/'pm.bin').read_bytes()
    desktop=(OUT/'desktop.bin').read_bytes()
    assert 0<len(desktop)<=0x40000 and len(desktop)%512==0
    checksum=0
    for c in desktop: checksum=(checksum*33+c)&0xffffffff
    struct.pack_into('>4sII',disk,320*512,b'DSK1',len(desktop),checksum)
    disk[321*512:321*512+len(desktop)]=desktop
    disk[2048*512:18432*512]=fat(16384)
    disk[18432*512:scratch*512]=hfs_image
    disk[scratch*512:]=fat(2880)
    return disk

if __name__=='__main__':
    disk=(OUT/'Win68K-SE30.dsk').read_bytes()
    hd=hard(disk[1024:1024+63488],hfs())
    (OUT/'Win68K.hd').write_bytes(hd)
    # Keep only populated sectors. The kernel is already in the floppy boot
    # payload, so omit its duplicate Apple_Driver bootstrap from the RAM disk.
    image=bytearray(disk)
    assert image[:1024].count(b'W68A')==1
    image[:1024]=image[:1024].replace(b'W68A',b'W68F')
    sectors=[i for i in range(len(hd)//512) if not 64<=i<189 and any(hd[512*i:512*(i+1)])]
    assert len(sectors)<=960 and len(hd)==25408*512
    body=b''.join(hd[512*i:512*(i+1)] for i in sectors)
    checksum=0
    for c in body: checksum=(checksum*33+c)&0xffffffff
    struct.pack_into('>4sII%dH'%len(sectors),image,126*512,b'W6R1',len(sectors),checksum,*sectors)
    image[130*512:130*512+len(body)]=body
    assert len(image)==1474560
    (OUT/'Win68K-Desktop.dsk').write_bytes(image)
    external=(OUT/'external.bin').read_bytes()
    assert len(external)==1024 and b'W68G' in external
    (OUT/'Win68K-External.dsk').write_bytes(external+image[1024:])
    print('Single desktop floppy:',130+len(sectors),'sectors used,',960-len(sectors),'spare RAM sectors')
    for name,n in [('DOS1440',2880),('DOS720',1440)]:
        (OUT/(name+'.dsk')).write_bytes(fat(n))
    print('Built dedicated SCSI boot disk with FAT16 and HFS, plus 1.44 MB and 720 KB FAT12 media')
