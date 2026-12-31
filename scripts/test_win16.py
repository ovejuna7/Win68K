"""Run isolated Win16 desktop trials using read-only disposable floppies."""
import sys,subprocess,tempfile,shutil,hashlib
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def run(ram,port,two=False):
    source=root/'out/m82'
    d=Path(tempfile.mkdtemp(prefix='mac-',dir=source))
    print('Run',d,ram,port,flush=True)
    files=[root/'out/se30'/('Win68K-Desktop.dsk' if port==1 else 'Win68K-External.dsk'),source/'M7.dsk']
    for f in files:
        shutil.copyfile(f,d/f.name)
        (d/f.name).chmod(0o444)
    phase='m81' if two else 'm7'
    (d/'phase.txt').write_text(phase+'\n')
    shutil.copyfile(root/('tests/m87.lua' if two else 'tests/m82.lua'),d/(phase+'.lua'))
    subprocess.run([root/'local/tools/mame/mame.exe','macse30','-noreadconfig','-skip_gameinfo','-ramsize',ram,
        '-rompath',root/'local/roms','-mouse','-video','none','-sound','none','-nothrottle','-seconds_to_run','240',
        '-autoboot_delay','1','-autoboot_script',root/'tests/m4.lua','-snapview','native',f'-flop{port}',files[0].name],cwd=d,check=True)
    for f in files:
        if hashlib.sha256(f.read_bytes()).digest()!=hashlib.sha256((d/f.name).read_bytes()).digest():
            raise ValueError('Disposable disk changed')
    if not (d/(phase+'.ok')).exists(): raise ValueError('MAME trial failed')
    if not two:
        data=(d/'gates.txt').read_text()
        if [r.split()[0] for r in data.splitlines()]!=['server','zoom','lab','click']:
            raise ValueError('Missing API traces')
        return data
if __name__=='__main__':
    if '--two' in sys.argv:
        run('4M',1,True)
        sys.exit()
    if '--expanded' in sys.argv:
        run('128M',1)
        sys.exit()
    traces=[run('4M',1)]
    if '--all' in sys.argv:
        traces.extend([run('4M',2),run('128M',1)])
        run('4M',1,True)
        run('128M',1,True)
        if len(set(traces))!=1: raise ValueError('Different Win16 service paths')
        (root/'out/m82/gates.txt').write_text(traces[0])
