"""Fresh FAT12 volume. The stride deliberately fragments every multi-sector file."""
from pathlib import Path
import hashlib
import struct

out = Path("out/m7")
out.mkdir(exist_ok=True)
# mov ax,1234 / cmp / je / exit 1 / print / exit 42
probe = bytes.fromhex("b83412 3d3412 7405 b8014c cd21 ba1901 b409 cd21 b82a4c cd21") + b"BRANCH OK$"
assert probe[25:] == b"BRANCH OK$"
files = {"CHECK.COM": probe, "RENAME.COM": probe,
         # Echo the first letter of a supplied command tail via INT 21h/02.
         "TAIL.COM": bytes.fromhex("8a168200 b402 cd21 cd20"),
         "LOOP.COM": b"\xeb\xfe", "FAIL.COM": b"\x0f", "BIG.COM": bytes(65536)}
reader = (out/"READ.EXE").read_bytes()
def changed(offset,value):
    return reader[:offset]+value+reader[offset+len(value):]
files.update({"OUTPUT.COM":(out/"OUTPUT.COM").read_bytes(),"VECTOR.COM":(out/"VECTOR.COM").read_bytes(),"DEVICE.COM":(out/"DEVICE.COM").read_bytes(),"READ.EXE":reader,"SPLIT.TXT":b"."*507+b"MZ READ PASS",
              "SHORT.EXE":reader[:25],"RELOC.EXE":changed(32,b"\xff"*4),
              "SPACE.EXE":changed(10,b"\xff\xff"),"BADIP.EXE":changed(20,b"\xff\xff"),
              "BADSP.EXE":changed(14,b"\xff\xff"),"PAGE.EXE":changed(2,b"\x00\x02")})
for tag in (b"NE",b"LE",b"LX",b"PE"):
    files[tag.decode()+".EXE"] = changed(60,struct.pack("<I",64))[:64]+tag+reader[66:]
hello = Path("local/m7/HELLO.COM")
if hello.exists():
    assert hashlib.sha256(hello.read_bytes()).hexdigest()=="d05f210487a15efc6154a9612ba8a3f2b94c6e131ee593b08c88e3ad8b0cbaa6"
    files["HELLO.COM"]=hello.read_bytes()
    files["HELLO.TXT"]=hello.with_name("LICENSE.md").read_bytes()
game = Path("local/m7/CGTRIS.EXE")
if game.exists():
    assert hashlib.sha256(game.read_bytes()).hexdigest()=="619273ddc819ae36a7037e678e7443a6e039fef24898715fe46b2259ce86793f"
    files["CGTRIS.EXE"]=game.read_bytes()
    files["LICENSE.TXT"]=game.with_name("LICENSE").read_bytes()
files["MEMORY.COM"]=(out/"MEMORY.COM").read_bytes()
files["STRING.COM"]=(out/"STRING.COM").read_bytes()
# Same reader, with 384 KiB of minimum extra storage in its MZ header.
files["LARGE.EXE"]=changed(10,struct.pack("<H",0x6000))
files["NATIVE.COM"]=(out/"NATIVE.COM").read_bytes()
click=Path("out/win16/click.exe").read_bytes()
if hashlib.sha256(click).hexdigest()!="2c1a65218a9e5ecd326da309de001716b958361b2b8849bd6bbaf1487d101db1":
    raise ValueError("Unexpected Win16 probe build. Preserve the prior click.exe and inspect the compiler output.")
files["CLICK.EXE"]=click
import sys
if '--win16-trials' in sys.argv:
    out=Path("out/m82")
    out.mkdir(exist_ok=True)
    for file,alias in [('vdmservw','TRIAL'),('wzoom','GLASS'),('wddespy','DDE'),('wheapwlk','HEAPS'),('wsamplew','SAMPLE'),('nmpservw','PIPE'),('netservw','NET'),('novservw','NOV'),('parservw','PAR')]:
        files[alias+'.EXE']=Path('local/tools/watcom/binw',file+'.exe').read_bytes()
    sys.path.insert(0,str(Path(__file__).resolve().parent))
    from ne_probe import module,linked,split_library
    for stem,library in [('DUAL',split_library()),('ZERO',split_library(False)),('OOBX',split_library(target=4))]:
        files[stem+'.EXE']=bytes(linked(7)).replace(b'MATH',stem.encode())
        files[stem+'.DLL']=library
    files['LINK.EXE']=bytes(linked())
    files['ORD.EXE']=bytes(linked(7))
    files['MISS.EXE']=bytes(linked(8))
    files['ROOM.EXE']=bytes(linked(7,True))
    files['MORE.EXE']=bytes(module())
    files['CUT.EXE']=files['MORE.EXE'][:-1]
    for name in ['LAB.EXE','MATH.DLL']:
        if (out/name).exists(): files[name]=(out/name).read_bytes()
disk = bytearray(1474560)
struct.pack_into("<3s8sHBHBHHBHHH",disk,0,b"\xeb\x3c\x90",b"M7 TEST ",512,1,1,2,224,2880,240,9,18,2)
disk[510:515] = b"\x55\xaa\xf0\xff\xff"
cluster = 2
for i,(name,data) in enumerate(files.items()):
    digest = hashlib.sha256(data).hexdigest()
    print(digest,name,len(data))
    if data == probe:
        assert digest == "f190b42d9cefac7b9eabf3c5641d58c8ed3293b342feac23c0b29b477c601937"
    if not (out/name).exists() or (out/name).read_bytes()!=data:
        (out/name).write_bytes(data)
    stem,ext = name.split(".")
    struct.pack_into("<11sB14xHI",disk,19*512+i*32,(stem.ljust(8)+ext.ljust(3)).encode(),32,cluster,len(data))
    for j in range(0,len(data),512):
        assert cluster < 2849
        addr = (31+cluster)*512
        piece = data[j:j+512]
        disk[addr:addr+len(piece)] = piece
        off = 512+cluster*3//2
        struct.pack_into("<H",disk,off,cluster+2 if j+512<len(data) else 4095)
        cluster += 2
disk[5120:9728] = disk[512:5120]
# Recover every fragmented file through its actual FAT chain.
for i,(name,data) in enumerate(files.items()):
    block,size=struct.unpack_from('<HI',disk,19*512+i*32+26)
    recovered=bytearray()
    while 2<=block<2849 and len(recovered)<size:
        pos=(31+block)*512
        recovered.extend(disk[pos:pos+512])
        block=struct.unpack_from('<H',disk,512+block*3//2)[0]>>(4 if block&1 else 0)&4095
    if block<4088 or size!=len(data) or recovered[:size]!=data: raise ValueError(name)
(out/"M7.dsk").write_bytes(disk)
