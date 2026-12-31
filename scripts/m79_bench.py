"""Benchmarks run on MAME's 68030. Only emulated keyboard/mouse and media input."""
from pathlib import Path
import argparse
import hashlib
import re
import shutil
from statistics import median
import subprocess
import tempfile

root=Path(__file__).resolve().parents[1]

def setup(alpha5):
    global out,archive,base,version,expected
    base,version=('alpha5','m710') if alpha5 else ('alpha4','m79')
    out=root/'out'/version
    out.mkdir(exist_ok=True)
    archive=root/'local/archives'/('v0.1.0-'+base)
    expected=('aee4ea8e10a2f6a1ddd04a6dd5675b7b9bd36746d3d0417a77affb163b70b6e1'
              if alpha5 else '61cbff808e3cf5060c20f155c751dad79c284863cf916f3aaacebd19fe80b804')

def digest(f):
    return hashlib.sha256(f.read_bytes()).hexdigest()

def run(ram,baseline,probe=False):
    name=base if baseline else version
    src=archive/f'Win68K-v0.1.0-{base}-SE30.dsk' if baseline else root/'out/se30/Win68K-Desktop.dsk'
    if baseline:
        assert digest(src)==expected
    data=root/'out/m7/M7.dsk'
    folder=Path(tempfile.mkdtemp(prefix=f'{name}-{ram}M-',dir=out))
    print(folder,flush=True)
    for source,target in [(src,'boot.dsk'),(data,'M7.dsk')]:
        dest=folder/target
        shutil.copyfile(source,dest)
        dest.chmod(0o444)
    (folder/'phase.txt').write_text('m7\n')
    (folder/'m7.lua').write_text('local probe='+str(probe).lower()+'\nlocal baseline='+str(name=='alpha4').lower()+'\nlocal native='+str(name in ('m710','alpha8','m88')).lower()+'\nlocal arithmetic='+str(base in ('alpha5','alpha8')).lower()+
                                 '\n'+(root/'tests/m79.lua').read_text())
    cmd=[root/'local/tools/mame/mame.exe','macse30','-noreadconfig','-skip_gameinfo',
         '-ramsize',str(ram)+'M','-rompath',root/'local/roms','-mouse','-video','none','-sound','none',
         '-nothrottle','-seconds_to_run','360','-autoboot_delay','1',
         '-autoboot_script',root/'tests/m4.lua','-snapview','native','-flop1','boot.dsk']
    with (folder/'log.txt').open('w') as log:
        log.write(f'{name} {ram} MiB SHA256 {digest(src)} {digest(data)}\n')
        log.flush()
        proc=subprocess.run(cmd,cwd=folder,stdout=log,stderr=subprocess.STDOUT,timeout=180)
    text=(folder/'log.txt').read_text()
    print(text,flush=True)
    assert proc.returncode==0 and (folder/'m7.ok').is_file(),folder
    assert digest(src)==digest(folder/'boot.dsk') and digest(data)==digest(folder/'M7.dsk')

    assert f"ROM top={ram<<20:08x}" in text
    if probe:
        return
    rows=[dict(re.findall(r"(\w+)=([\d.]+)",line)) for line in text.splitlines() if line.startswith('GAME ')]
    assert len(rows)==3
    assert all(int(r["start"])==1280 and int(r["checkpoint"])==101376 and int(r["total"])==205824 for r in rows)
    summary={k:median(float(r[k]) for r in rows) for k in ("load","ips","input","shift","interval")}
    first,last,elapsed=re.search(r"STRING from=(\d+) to=(\d+) seconds=([\d.]+)",text).groups()
    summary["rep"]=round((int(last)-int(first))/float(elapsed))
    if base in ('alpha5','alpha8'):
        first,last,elapsed=re.search(r"SERIES from=(\d+) to=(\d+) seconds=([\d.]+)",text).groups()
        summary["series"]=round((int(last)-int(first))/float(elapsed))
    print("SUMMARY",name,ram,summary,flush=True)
    return summary

if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('--compare',action='store_true')
    ap.add_argument('--baseline',action='store_true')
    ap.add_argument('--probe',action='store_true')
    ap.add_argument('sizes',type=int,nargs='*',default=[4,8,128])
    ap.add_argument('--alpha5',action='store_true')
    ap.add_argument('--alpha8',action='store_true')
    args=ap.parse_args()
    setup(args.alpha5)
    if args.alpha8:
        base,version='alpha8','m88'
        expected='4330d7262a6190895d7de11869639fc849e1318cf41498582be31911602e90d6'
        archive=root/'local/archives/v0.1.0-alpha8'
        out=root/'out/m82'
        out.mkdir(exist_ok=True)
    for size in args.sizes:
        if args.compare:
            old=run(size,True)
            new=run(size,False)
            ratios={k:round(new[k]/old[k] if k in ("ips","rep","series") else old[k]/new[k],3) for k in old}
            print("SPEEDUP",size,ratios,flush=True)
            if not args.alpha8: assert ratios["ips"]>1 and ratios["interval"]>1
            if args.alpha5:
                assert all(ratios[k]>1 for k in ("shift","series","rep"))
        else:
            run(size,args.baseline,args.probe)
