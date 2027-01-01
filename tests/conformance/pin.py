from pathlib import Path
import json,sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from build import build,root,here,sha,runner
def pins():
    paths=[root/'tests/module.c',root/'tests/memory.c',root/'src/platform/se30/reservations.h',root/'tests/trials.c',*root.glob('tests/*.h'),root/'CMakeLists.txt',*here.glob('*.py'),here/'capture.lua',here/'host.c',*(here/'probes').glob('*')]
    for folder in ('dos','x86','core','platform/m68k'):
        paths.extend(f for f in (root/'src'/folder).glob('*') if f.suffix in ('.c','.h','.inc'))
    return {p.relative_to(root).as_posix():sha(p.read_bytes()) for p in sorted(paths)}
if __name__=='__main__':
    build.mkdir(exist_ok=True,parents=True)
    p=build/'host-inputs.json'
    if 'before' in sys.argv:
        p.write_text(json.dumps(pins(),indent=2))
    else:
        old=json.loads(p.read_text())
        curr=pins()
        delta=[k for k in old.keys()|curr.keys() if old.get(k)!=curr.get(k)]
        if delta:sys.exit('Drift: '+', '.join(delta))
        print('unchanged',len(old),sha(p.read_bytes()),'runner',sha(runner.read_bytes()))
