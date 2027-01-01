"""Check original resources in the linked payloads and both actual floppy maps."""
from pathlib import Path
from hashlib import sha256
from struct import unpack_from, pack_into
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root/'scripts'))
from se30_layout import L
import desktop_art
import retail_art
import check_wine16 as wine
from check_win16_exports import check
from pm_resources import build

out = root/'out/se30'


def verify(condition, reason):
    if not condition:
        raise ValueError(reason)


def rejects(function, *args):
    try:
        function(*args)
    except ValueError:
        return
    raise ValueError('Unexpectedly accepted invalid input')


def unpack(disk):
    verify(len(disk)==1474560 and disk[L.MAP*512:L.MAP*512+4]==b'W6R1', 'Boot header')
    count, checksum=unpack_from('>II',disk,L.MAP*512+4)
    verify(0<count<=L.SLOTS-L.WRITE_RESERVE,'Sector count')
    sectors=unpack_from(f'>{count}H',disk,L.MAP*512+12)
    verify(sorted(set(sectors))==list(sectors) and sectors[-1]<L.SECTORS,'Sector map')
    result=bytearray(L.SECTORS*512)
    total=0
    for i,sector in enumerate(sectors):
        data=disk[(L.BODY+i)*512:(L.BODY+1+i)*512]
        for b in data:
            total=(total*33+b)&0xffffffff
        result[sector*512:(sector+1)*512]=data
    verify(total==checksum,'RAM disk integrity')
    return result


def test_inputs():
    specs, gates=check()
    verify(len(specs)==1425 and len(gates)>=481, 'Unexpected Wine or core inventory')
    clip=specs['GDI',173]
    verify(wine.compare('GETCLIPRGN',2,clip)=='match' and
           wine.compare('GETCLIPRGN',4,clip).startswith('callee'), 'Win16 cleanup')
    verify(wine.compare('RECTINREGION',6,specs['GDI',181])=='alias','GDI alias')
    verify(wine.compare('_WSPRINTF',0,specs['USER',420])=='caller cleanup','C cleanup')
    with tempfile.TemporaryDirectory() as tmp:
        directory=Path(tmp)
        rejects(retail_art.overlay,directory,desktop_art.resources())
        rejects(build,directory)
        bad=directory/'bad.vmdk'
        bad.write_bytes(bytes(512))
        rejects(retail_art.overlay,bad,desktop_art.resources())
        # Synthetic 32x32 monochrome icon, then a resource past EOF.
        ne=bytearray(512)
        ne[:2]=b'MZ'
        pack_into('<I',ne,60,64)
        ne[64:66]=b'NE'
        pack_into('<HH',ne,100,64,88)
        pack_into('<HHH4xHH2xH',ne,128,0,0x8003,1,192,304,0x8001)
        pack_into('<IiiHHI',ne,192,40,32,64,1,1,0)
        ne[236:239]=bytes([255])*3
        icon=directory/'CALC.EXE'
        icon.write_bytes(ne)
        generic=desktop_art.resources()
        pm,desk,cards=retail_art.overlay(directory,generic)
        verify(pm[:9424]==generic[0][:9424] and pm[9424:9680]==bytes(256)
               and pm[9680:]==generic[0][9680:] and desk==generic[1] and cards==generic[2],
               'Private overlay touched unrelated data')
        rejects(retail_art.ne_resources,ne[:495])
        pack_into('<H',ne,128,31)
        rejects(retail_art.ne_resources,ne)


def test_images():
    pm,desk,cards=desktop_art.resources()
    for name,data,size in [('pm.bin',pm,32768),('desk-art.bin',desk,4484),('cards.bin',cards,57888)]:
        verify(len(data)==size and (out/name).read_bytes()==data, 'Unexpected artwork '+name)
    verify(len(set(bytes(cards[i:i+864]) for i in range(0,len(cards),864)))==67, 'Duplicate cards')
    verify(len(set(bytes(pm[i:i+256]) for i in [6352+256*j for j in range(8)]+[9168,9424]))==10,
           'Duplicate icons')
    verify(desk in (out/'desktop.bin').read_bytes() and cards in (out/'SOL.68K').read_bytes(),
           'Linked artwork differs')
    hd=bytearray((out/'Win68K.hd').read_bytes())
    hd[L.DRIVER*512:(L.DRIVER+1)*512+L.TRANSFER]=bytes(L.TRANSFER+512)
    verify(hd[L.ART*512:L.HEADER*512]==pm and desk in hd, 'Wrong desktop on disk')
    sol=(out/'SOL.68K').read_bytes()
    data=(L.SYSTEM+1+2*32+32)*512
    verify(all(hd[data+(86+2*i)*1024:data+(86+2*i)*1024+len(sol[j:j+1024])]==sol[j:j+1024]
               for i,j in enumerate(range(0,len(sol),1024))), 'Wrong deck on disk')
    for name in ('Win68K-Desktop.dsk','Win68K-External.dsk'):
        disk=(out/name).read_bytes()
        verify(unpack(disk)==hd,'Mismatch in '+name)
        print('PASS original resource build', name, sha256(disk).hexdigest())


if __name__=='__main__':
    test_inputs()
    test_images()
