"""Read MAME's saved media independently of DOS/68K. Fail on any mismatch."""
from pathlib import Path
import struct
import sys
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'local/tools/python'))
sys.path.insert(0,str(ROOT/'scripts'))
from se30_layout import L
from machfs import Volume

def verify(ok,what):
    if not ok:
        raise ValueError(what)

def files(image):
    def word(pos):
        return int.from_bytes(image[pos:pos+2],'little')
    sectors=word(19)
    verify(len(image)==sectors*512 and word(11)==512,'BPB size')
    table=word(14)*512
    length=word(22)*512
    root=table+2*length
    fat=image[table:table+length]
    verify(fat==image[table+length:root],'FAT mirror mismatch')
    base=root+word(17)*32
    unit=image[13]*512
    wide=(len(image)-base)//unit>=4085
    seen=set()
    result={}
    for i in range(root,base,32):
        if not image[i]: break
        if image[i]==229 or image[i+11]&24: continue
        name=image[i:i+8].rstrip()+b'.'+image[i+8:i+11].rstrip()
        verify(name not in result,'duplicate name')
        size=int.from_bytes(image[i+28:i+32],'little')
        k=word(i+26)
        data=bytearray()
        while k<(65528 if wide else 4088):
            start=base+(k-2)*unit
            verify(k>=2 and start+unit<=len(image) and k not in seen,'invalid or shared cluster')
            seen.add(k)
            data.extend(image[start:start+unit])
            offset=k*2 if wide else k*3//2
            val=int.from_bytes(fat[offset:offset+2],'little')
            k=val if wide else (val>>(4*(k%2)))&4095
        verify(len(data)-unit<size<=len(data),'chain length')
        result[name.decode()]=bytes(data[:size])
    return result

def profiles(disk):
    # Walk the actual FAT16 subdirectory independently from the guest.
    u16=lambda b,i:struct.unpack_from('<H',b,i)[0]
    first=1+2*u16(disk,22)
    root=disk[first*512:(first+32)*512]
    data=disk[(first+32)*512:]
    fat=disk[512:512+u16(disk,22)*512]
    names=[i for i in range(0,len(root),32) if root[i:i+11]==b'WINDOWS    ']
    verify(len(names)==1,'WINDOWS directory missing')
    start=(u16(root,names[0]+26)-2)*1024
    directory=data[start:start+1024]
    entries={}
    used=set()
    click_offset=544
    for i in range(64,click_offset+32,32):
        d=directory[i:i+32]
        k=u16(d,26)
        body=bytearray()
        while k<65528:
            verify(k>=2 and k not in used,'overlapping settings chains')
            used.add(k)
            body.extend(data[1024*(k-2):1024*(k-1)])
            k=u16(fat,k*2)
        size=int.from_bytes(d[28:32],'little')
        if i==click_offset:
            verify(d[:11]==b'CLICK   EXE' and size==2064 and len(body)==3072 and
                   body[:size]==(ROOT/'out/win16/click.exe').read_bytes(),'Win16 executable mismatch')
            print('PASS CLICK.EXE directory entry, chain and contents')
            continue
        if i==512:
            verify(d[:11]==b'SOL     68K' and len(body)==(size+1023)//1024*1024 and
                   body[:size]==(ROOT/'out/se30/SOL.68K').read_bytes(),'Solitaire module mismatch')
            print('PASS SOL.68K directory entry, chain and contents')
            continue
        verify(len(body)==size,'settings length')
        if not d[11]&2:
            entries[(d[:8].rstrip()+b'.'+d[8:11]).decode()]=bytes(body)
    ini=entries.pop('PROGMAN.INI')
    verify(b'Order=5 ' in ini and b'Group5=C:\\WINDOWS\\GROUP5.GRP' in ini,'program group order')
    verify(len(entries)==5,'group count')
    for name,b in entries.items():
        verify(b[:4]==b'PMCC' and u16(b,6)==len(b) and
               sum(n[0] for n in struct.iter_unpack('<H',b))%65536==0,'group checksum '+name)
        def string(p):
            return b[u16(b,p):].split(b'\0',1)[0]
        items=[]
        for j in range(u16(b,32)):
            pos=u16(b,34+j*2)
            items.append((string(pos+18),string(pos+20)))
            verify(u16(b,pos+8)==128 and u16(b,pos+10)==128,'icon size')
            verify(u16(b,pos+16)+128<=len(b),'icon offset')
        if name=='GROUP5.GRP':
            verify(string(22).lower()==b'tools' and
                   items==[(b'browse',b'WINFILE.EXE'),(b'MS-DOS Prompt',b'COMMAND.COM')],'moved shortcuts')
        if name=='MAIN.GRP':
            verify(len(items)==3 and all(cmd!=b'COMMAND.COM' for _,cmd in items),'source group')
        if name=='STARTUP.GRP':
            verify(items==[(b'Read Me',b'README.TXT')],'StartUp copy')
        if name=='ACCESSOR.GRP':
            verify((b'Win16 Counter',b'CLICK.EXE') in items,'Win16 shortcut')
        if name=='GAMES.GRP':
            verify(items==[(b'Solitaire',b'SOL.68K')],'Solitaire shortcut')
    print('PASS PROGMAN.INI order, five PMCC checksums, icon records and persisted item move')

def check(folder):
    orig=ROOT/'out/se30'
    hd=(folder/'Win68K.hd').read_bytes()
    before=(orig/'Win68K.hd').read_bytes()
    c,d,b=L.SYSTEM*512,L.HFS*512,L.EXCHANGE*512
    verify(hd[:c]==before[:c] and hd[d:b]==before[d:b],'bootstrap or HFS modified')
    for size in ('720','1440'):
        f='DOS'+size+'.dsk'
        verify((folder/f).read_bytes()==(orig/f).read_bytes(),'floppy changed')
    system=files(hd[c:d])
    profiles(hd[c:d])
    exchange=files(hd[b:])
    for old,new,names in [(files(before[c:d]),system,{'MACNOTE.TXT','MACNOTE.ADF','FLOPPY.TXT','FROM720.TXT'}),
                          (files(before[b:]),exchange,{'CHAIN.TXT'})]:
        verify(new.keys()==old.keys()|names and old.items()<=new.items(),'incorrect directory or overwritten file')
    verify(system['FLOPPY.TXT']==files((orig/'DOS1440.dsk').read_bytes())['FLOPPY.TXT'],'1440 data')
    verify(system['FROM720.TXT']==files((orig/'DOS720.dsk').read_bytes())['SAMPLE.TXT'],'720 data')
    verify(exchange['CHAIN.TXT']==system['SAMPLE.TXT'],'fragmented copy')
    vol=Volume()
    vol.read(hd[d:b])
    mac=vol['MACNOTE.TXT']
    verify(system['MACNOTE.TXT']==bytes(mac.data),'HFS data fork')
    side=system['MACNOTE.ADF']
    verify(struct.unpack_from('>II16xH',side)==(0x51607,0x20000,2),'AppleDouble header')
    entries={}
    for i in (26,38):
        ident,offset,n=struct.unpack_from('>III',side,i)
        entries[ident]=side[offset:offset+n]
    verify(len(entries[9])==32 and entries[9][:8]==mac.type+mac.creator,'Finder info')
    verify(entries[2]==bytes(mac.rsrc) and len(entries[2])>0,'resource fork')
    (folder/'Exchange.dsk').write_bytes(hd[b:])
    print('PASS FAT12/16 mirrors and chains, existing files, floppy data, HFS data, Finder type/creator,',
          len(entries[2]),'resource bytes and unchanged boot area')

if __name__=='__main__':
    check(Path(sys.argv[1]))
