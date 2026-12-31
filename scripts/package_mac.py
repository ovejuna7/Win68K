"""Pack one position-independent 68k text segment into a nonbootable HFS disk."""
from pathlib import Path
from struct import pack
import sys

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / 'local/tools/python'))
from macresources import Resource, make_file, parse_file
from machfs import File, Volume

out = root / 'out/mac'
code = (out / 'segment.raw').read_bytes()
if not 0 < len(code) < 32764:
    raise ValueError('expected one small segment')
# A5+32 jump table with a single unloaded entry to CODE 1, offset 0.
jump = pack('>4I4H', 40, 256, 8, 32, 0, 0x3f3c, 1, 0xa9f0)
segment = pack('>HH', 0, 1) + code
size = pack('>HII', 0, 512*1024, 256*1024)
resources = [
    Resource(b'CODE', 0, attribs=0x20, data=jump),
    Resource(b'CODE', 1, attribs=0x10, data=segment),
    Resource(b'SIZE', -1, data=size),
]
app = File()
app.type, app.creator = b'APPL', b'W68K'
app.rsrc = make_file(resources, align=2)
disk = Volume()
disk.name = 'Win68K Demo'
disk['Win68K'] = app
image = disk.write(size=1440*1024, desktopdb=False, bootable=False)
check = Volume()
check.read(image)
file = check['Win68K']
fork = {(r.type, r.id): bytes(r) for r in parse_file(file.rsrc)}
if (len(image) != 1474560 or file.type != b'APPL' or file.creator != b'W68K'
        or fork != {(b'CODE', 0): jump, (b'CODE', 1): segment, (b'SIZE', -1): size}):
    raise ValueError('HFS round trip failed')
(out / 'Win68K.dsk').write_bytes(image)
print(f'Verified HFS disk, APPL/W68K, CODE 0/1, SIZE -1, {len(code)} code bytes')
