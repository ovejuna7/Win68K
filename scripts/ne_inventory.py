"""Read-only inventory of Win16 application candidates in the installed tools."""
from pathlib import Path
from hashlib import sha256
import struct

def inspect(path):
    b=path.read_bytes()
    if len(b)<64 or b[:2]!=b'MZ': return
    base=int.from_bytes(b[60:64],'little')
    h=b[base:]
    if len(h)<64 or h[:2]!=b'NE' or h[54]!=2: return
    def u(i): return struct.unpack_from('<H',h,i)[0]
    def name(i):
        a=u(42)+i
        return h[a+1:a+1+h[a]].decode('latin1').upper()
    modules=[name(u(u(40)+2*i)) for i in range(u(30))]
    shift=u(50) or 9
    print(path.name,len(b),sha256(b).hexdigest(),u(28),'segments',u(38)-u(36),
          'resource header bytes',f'flags {u(12):04x} entry {u(22)}:{u(20):04x} data {u(14)} SS:SP {u(26)}:{u(24)} stack {u(18)} heap {u(16)}')
    calls=set()
    for i in range(u(28)):
        r=u(34)+8*i
        if not u(r+4)&256: continue
        at=(u(r)<<shift)+(u(r+2) or 65536)
        for j in range(int.from_bytes(b[at:at+2],'little')):
            t,k,src,mod,n=struct.unpack_from('<BBHHH',b,at+2+8*j)
            if k&3 in (1,2):
                calls.add(modules[mod-1]+'.'+(str(n) if k&3==1 else name(n)))
    print(len(calls),' '.join(sorted(calls)))

if __name__=='__main__':
    for path in sorted(Path('local/tools/watcom/binw').glob('*.exe'),key=lambda p:p.stat().st_size):
        inspect(path)
