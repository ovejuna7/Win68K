"""Build the original QW1 probes using the project Watcom installation."""
import os,subprocess,sys,json,hashlib
from pathlib import Path
here=Path(__file__).resolve().parent
root=here.parents[1]
build=root/'out/conformance'
runner=root/'out/host/Release/conformance.exe'
def sha(b):return hashlib.sha256(b).hexdigest()
def compile_probes():
    build.mkdir(exist_ok=True,parents=True)
    w=root/'local/tools/watcom'
    env=dict(os.environ,WATCOM=str(w),INCLUDE=f'{w}/h;{w}/h/win',TEMP=str(build),TMP=str(build))
    env['PATH']=f"{w}/binnt64;{w}/binnt;"+os.environ['PATH']
    sys.path.insert(0,str(root/'scripts'))
    from ne_inventory import inspect
    for f in sorted((here/'probes').glob('q*.c')):
        args=['-q','-bt=windows','-l=windows','-ml','-2','../../tests/conformance/probes/'+f.name]
        if f.stem in ['q002','q003']: args.append('commdlg.lib')
        subprocess.run([w/'binnt64/wcl.exe',*args],cwd=build,env=env,check=True)
        exe=build/(f.stem+'.exe')
        inspect(exe)
        print('source',sha(f.read_bytes()),'report.h',sha((f.parent/'report.h').read_bytes()))
if __name__=='__main__':compile_probes()
