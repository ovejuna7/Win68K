"""Paired guest-time ClickCount benchmark, with read-only floppy copies."""
from pathlib import Path
import hashlib, shutil, subprocess, tempfile
root=Path(__file__).resolve().parents[1]
def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def run(name,ram,src):
    d=Path(tempfile.mkdtemp(prefix='click-',dir=root/'out/m82'))
    boot=d/'boot.dsk'
    shutil.copyfile(src,boot)
    boot.chmod(0o444)
    print(name,ram,d,digest(src),flush=True)
    (d/'phase.txt').write_text('m81\n')
    shutil.copyfile(root/'tests/m88.lua',d/'m81.lua')
    subprocess.run([root/'local/tools/mame/mame.exe','macse30','-noreadconfig','-skip_gameinfo','-ramsize',ram,
        '-rompath',root/'local/roms','-mouse','-video','none','-sound','none','-nothrottle','-seconds_to_run','90',
        '-autoboot_delay','1','-autoboot_script',root/'tests/m4.lua','-snapview','native','-flop1',boot.name],
        cwd=d,check=True,timeout=180)
    if digest(src)!=digest(boot) or not (d/'m81.ok').exists(): raise ValueError(d)

if __name__=='__main__':
    old=root/'local/archives/v0.1.0-alpha8/Win68K-v0.1.0-alpha8-SE30.dsk'
    if digest(old)!='4330d7262a6190895d7de11869639fc849e1318cf41498582be31911602e90d6':
        raise ValueError('Unexpected alpha8 floppy')
    for ram in ('4M','128M'):
        run('alpha8',ram,old)
        run('candidate',ram,root/'out/se30/Win68K-Desktop.dsk')
