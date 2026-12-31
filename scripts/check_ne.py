"""Inspect the compiler output, without executing any Win16 instructions."""
import sys
from pathlib import Path
from struct import unpack_from

data = Path(sys.argv[1]).read_bytes()
ne = unpack_from('<I',data,0x3c)[0]
if data[:2]!=b'MZ' or data[ne:ne+2]!=b'NE' or data[ne+0x36]!=2:
    raise ValueError('Expected a Windows NE image')
def word(at):
    return unpack_from('<H',data,at)[0]
modules = set()
for i in range(word(ne+0x1e)):
    off = ne+word(ne+0x2a)+word(ne+word(ne+0x28)+2*i)
    modules.add(data[off+1:off+1+data[off]].decode('ascii').upper())
if not {'KERNEL','GDI','USER'} <= modules:
    raise ValueError(f'Missing imports in {modules}')
print('PASS Windows NE,', word(ne+0x1c),'segments, imports', ', '.join(sorted(modules)))
