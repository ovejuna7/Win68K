"""Only in-memory 1.44 MiB FAT12 and known Win68K exchange geometry."""
import struct,re
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'scripts'))
from se30_layout import L
SIZE=L.FLOPPY*512
TEXT=b'alpha\r\nsecond line\r\n'
def key(name):
    if not re.fullmatch(r'[A-Z0-9_]{1,8}\.[A-Z0-9_]{1,3}',name):raise ValueError(name)
    a,b=name.split('.')
    return (a.ljust(8)+b.ljust(3)).encode('ascii')
def make(files):
    disk=bytearray(SIZE)
    struct.pack_into("<3s8sHBHBHHBHHHII",disk,0,b'\xeb\x3c\x90',b'QWIN16  ',512,1,1,2,224,2880,240,9,18,2,0,0)
    disk[510:515]=b'\x55\xaa\xf0\xff\xff'
    cl=2
    for i,(name,data) in enumerate(files.items()):
        end=cl+(len(data)+511)//512
        if i>=224 or end>2849 or not data:raise ValueError(name)
        struct.pack_into('<11sB10xHHHI',disk,9728+32*i,key(name),32,0,0x1821,cl,len(data))
        offset=(31+cl)*512
        disk[offset:offset+len(data)]=data
        while cl<end:
            at=512+3*cl//2
            before=struct.unpack_from('<H',disk,at)[0]
            k=cl+1 if cl+1<end else 4095
            struct.pack_into('<H',disk,at,(before&15)|(k<<4) if cl&1 else (before&61440)|k)
            cl+=1
    disk[5120:9728]=disk[512:5120]
    return bytes(disk)
def exchange(disk):
    if len(disk)==SIZE:return disk
    if len(disk)!=L.SECTORS*512 or disk[0:2]!=b'ER':raise ValueError('unknown disk geometry')
    for i in range(1,64):
        p=i*512
        if disk[p:p+2]!=b'PM':break
        if disk[p+48:p+80].split(b'\0')[0]==b'DOS_FAT_12':
            if struct.unpack_from('>II',disk,p+8)!=(L.EXCHANGE,L.FLOPPY):raise ValueError('exchange bounds')
            return disk[L.EXCHANGE*512:]
    raise ValueError('exchange missing')
def extract(disk,name):
    disk=exchange(disk)
    if disk[11:28]!=struct.pack('<HBHBHHBHHH',512,1,1,2,224,2880,240,9,18,2) or disk[510:512]!=b'\x55\xaa':
        raise ValueError('FAT geometry')
    if disk[512:5120]!=disk[5120:9728]:raise ValueError('FAT mirrors')
    rows=[]
    for p in range(9728,16896,32):
        if not disk[p]:break
        if disk[p:p+11]==key(name) and not disk[p+11]&24:rows.append(p)
    if len(rows)!=1:raise ValueError(f'{name}: expected one file, found {len(rows)}')
    cl,n=struct.unpack_from('<HI',disk,rows[0]+26)
    data=bytearray()
    seen=set()
    if not 0<n<=SIZE:raise ValueError('size')
    while len(data)<n:
        if not 2<=cl<=2848 or cl in seen:raise ValueError('broken chain')
        seen.add(cl)
        data+=disk[(31+cl)*512:(32+cl)*512]
        k=struct.unpack_from('<H',disk,512+cl*3//2)[0]
        cl=k>>4 if cl&1 else k&4095
    if cl<4088:raise ValueError('long chain')
    return bytes(data[:n])
if __name__=='__main__':
    import sys
    sys.stdout.buffer.write(extract(Path(sys.argv[1]).read_bytes(),sys.argv[2]))
