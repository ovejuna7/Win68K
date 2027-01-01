"""Encode the same checked native gate order with 16-bit string offsets."""
from pathlib import Path
import argparse
import struct
import subprocess
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from check_wine16 import read_imports,ROOT
from se30_layout import L

def encode(rows):
    pool={}
    size=0
    for col in (0,1):
        for row in rows:
            text=row[col]
            if not text.isascii() or not text.isidentifier():
                raise ValueError('unsafe import spelling')
            if text not in pool:
                pool[text]=size
                size+=len(text)+1
    if size>65535 or len(set((m,int(o)) for m,_,o,_ in rows))!=len(rows):
        raise ValueError('oversize or duplicate import table')
    out=['/* Generated from the canonical table in win16.c. */','const char ne_strings[]=']
    out.extend('"'+s+r'\0"' for s in pool)
    out.append(';\nconst NEImport ne_imports[NE_APIS]={')
    for m,name,o,b in rows:
        if pool[m]>255 or not 0<=int(o)<=65535 or not 0<=int(b)<=255:
            raise ValueError('import field overflow')
        out.append('    {%d,%d,%d,%d},'%(pool[name],int(o),pool[m],int(b)))
    out.append('};\n_Static_assert(NE_APIS==%d,"gate count");'%len(rows))
    return '\n'.join(out)+'\n'

def verify(folder,rows,nm):
    # Check the bytes that actually ship, including the layout assumed by
    # the 68030 ordinal scanner. Read symbol positions from this exact link.
    symbols=subprocess.check_output([nm,'-S',folder/'kernel.elf'],text=True)
    image=(folder/'desktop.bin').read_bytes()
    def data(name):
        record,=[line.split() for line in symbols.splitlines() if line.endswith(' '+name)]
        start=int(record[0],16)-L.DESKTOP
        size=int(record[1],16)
        if not (0<=start<start+size<=len(image)):
            raise ValueError(name+' outside desktop')
        return image[start:start+size]
    strings=data('ne_strings')
    gates=data('ne_imports')
    if len(gates)!=6*len(rows):
        raise ValueError('gate stride or count')
    def string(offset):
        return strings[offset:strings.index(0,offset)].decode('ascii')
    for i,(m,name,o,b) in enumerate(rows):
        j,a,k,v=struct.unpack_from('>HHBB',gates,i*6)
        if (string(k),string(j),a,v)!=(m,name,int(o),int(b)):
            raise ValueError('linked import mismatch at gate '+str(i))
    print('PASS',len(rows),'linked gates, module, name, ordinal and argument bytes')

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    mode=parser.add_mutually_exclusive_group()
    mode.add_argument('--native',action='store_true')
    mode.add_argument('--verify',type=Path,metavar='SE30_OUTPUT')
    parser.add_argument('--nm',type=Path,default=ROOT/'local/tools/gcc/m68k-elf/bin/m68k-elf-nm.exe')
    args=parser.parse_args()
    if args.verify:
        verify(args.verify,read_imports(),args.nm)
    else:
        path=ROOT/'out'/('cpu' if args.native else 'se30')/'imports.inc'
        path.parent.mkdir(exist_ok=True,parents=True)
        path.write_text(encode(read_imports()),encoding='ascii')
