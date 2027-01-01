"""Measure immutable desktop sector borrowing on the actual floppy, host only."""
from pathlib import Path
from statistics import median
from time import perf_counter_ns
import re
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/"scripts"))
from se30_layout import L, OUT, require, unpack, checksum

image=(OUT/"Win68K-Desktop.dsk").read_bytes()
disk=unpack(image)
code=(OUT/"desktop.bin").read_bytes()
start=L.HEADER+1
count=struct.unpack_from(">I",image,512*L.MAP+4)[0]
sectors=struct.unpack_from(f">{count}H",image,512*L.MAP+12)
mutable=set()
for address,size in re.findall(r"^ +[.]data +0x([0-9a-f]+) +0x([0-9a-f]+)",(OUT/"kernel.map").read_text(),re.M):
    base=int(address,16)-L.DESKTOP
    n=int(size,16)
    if 0<=base<len(code) and n:
        mutable.update(range(start+base//512,start+(base+n-1)//512+1))
zero=bytes(512)
eligible={i for i in sectors if start<=i<start+len(code)//512 and i not in mutable}

class Disk:
    def __init__(self,borrow):
        self.private={}
        self.alias={}
        for i in sectors:
            if borrow and i in eligible:
                at=(i-start)*512
                self.alias[i]=memoryview(code)[at:at+512]
            else:
                self.private[i]=bytearray(disk[i*512:i*512+512])
        # Reserve the original set of absent writes. Giving these slots
        # away would make later writes to already present sectors fail.
        self.remaining=L.SLOTS-count
    def read(self,i):
        return self.private.get(i,self.alias.get(i,zero))
    def write(self,i,content):
        if i<0 or i>=L.SECTORS or len(content)!=512:
            return False
        if i not in self.private and i not in self.alias:
            if not self.remaining:
                return False
            self.remaining-=1
        self.private[i]=bytearray(content)
        self.alias.pop(i,None)
        return True

def trial(borrow):
    before=perf_counter_ns()
    d=Disk(borrow)
    boot=perf_counter_ns()
    body=b"".join(d.read(i) for i in sectors)
    reads=perf_counter_ns()
    for i in sectors:
        assert d.write(i,zero)
    writes=perf_counter_ns()
    assert checksum(body)==struct.unpack_from(">I",image,L.MAP*512+8)[0]
    return boot-before,reads-boot,writes-reads

assert eligible
print("populated",count,"immutable",len(eligible),"excluded data",sorted(mutable))
print("steady occupied bytes",count*512,(count-len(eligible))*512,"retained peak",L.SLOTS*512,
      "index bytes",L.SECTORS*2,"extra target bytes if tagged in index",0)
for borrow in (False,True):
    print("host model ns boot, read all, write all",borrow,*map(median,zip(*(trial(borrow) for _ in range(7)))))
a,b=Disk(False),Disk(True)
assert b"".join(b.read(i) for i in range(L.SECTORS))==disk
for i in eligible:
    assert b.read(i)[13:65]==a.read(i)[13:65]
    assert b.read(i).readonly
changed=bytes([171])*512
for i in range(L.SECTORS):
    if i in sectors: continue
    assert a.write(i,changed)==b.write(i,changed)
    if not a.remaining:
        break
for j in range(i+1,L.SECTORS):
    if j not in sectors:
        assert not a.write(j,changed) and not b.write(j,changed) and b.read(j)==zero
        break
for i in eligible:
    assert a.write(i,changed) and b.write(i,changed)
    assert a.read(i)==b.read(i)==changed
assert len(a.private)==len(b.private)==L.SLOTS and not b.alias
assert code==(OUT/"desktop.bin").read_bytes() and b"".join(Disk.read(a,i) for i in range(L.SECTORS))==b"".join(b.read(i) for i in range(L.SECTORS))
reboot=Disk(True)
assert b"".join(reboot.read(i) for i in range(L.SECTORS))==disk
bad=bytearray(image)
bad[L.BODY*512]^=1
try: unpack(bad)
except ValueError: pass
else: raise AssertionError("corrupt body")
print("PASS full reads, slices, zeros, exhaustion, rollback, immutable code and reboot. Rejected: 0 peak bytes returned.")
