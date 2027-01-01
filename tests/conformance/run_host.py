"""Offline functional smoke, no firmware or shared build. New directory per attempt."""
import os,sys,subprocess,json,tempfile
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from build import build,runner,sha
from media import make,extract,TEXT
def run(name,cap,actions='',args='',dual=False):
    extra={'BROKEN.EXE':b'MZ'} if name=='Q009' else {}
    disk=make({name+'.EXE':(build/(name+'.exe')).read_bytes(),'IN.TXT':TEXT,**extra})
    work=Path(tempfile.mkdtemp(dir=build,prefix=f'{name}-{cap}-'))
    (work/'input.img').write_bytes(disk)
    command=[runner,'input.img']+(['--expanded'] if cap==640 else [])+[name+'.EXE']
    if dual:command=[runner,'duo',str(cap),name+'.EXE']
    env=dict(os.environ,WIN68K_ARGS=args,WIN68K_REPLAY=actions)
    r=subprocess.run(command,capture_output=True,timeout=15,cwd=work,env=env)
    (work/'trace.log').write_bytes(r.stdout+r.stderr)
    result=dict(case=name,capacityKiB=cap,exe=sha(extract(disk,name+'.EXE')),input=sha(disk),
                runner=sha(runner.read_bytes()),replay=actions,args=args,dual=dual,kind='host-interpreter',
                exit=r.returncode,last=r.stdout.decode('latin1').splitlines()[-1] if r.stdout else '')
    print(work.name,result['last'][:162])
    if disk!=(work/'input.img').read_bytes():raise ValueError('input changed')
    try:
        image=(work/'exchange.img').read_bytes()
        data=extract(image,name+('B' if name=='Q005' and args=='B' else '')+'.TXT')
        (work/'raw.txt').write_bytes(data)
        if dual:(work/'second.txt').write_bytes(extract(image,name+'B.TXT'))
        result.update(raw=sha(data),output=sha(image))
        print(len(data),data[:66])
    except (OSError,ValueError) as e:
        result['blocked']=str(e)
        print(e)
    (work/'run.json').write_text(json.dumps(result,indent=2))
    return work
if __name__=='__main__':
    for name in sys.argv[1:]:
        for cap in (384,640):run(name.upper(),cap)
