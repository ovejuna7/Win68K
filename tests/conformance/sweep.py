"""Isolated host matrix. Every assertion failure propagates. No emulator invocation."""
import sys,json,re,tempfile
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from run_host import run,build,runner,sha,extract,TEXT
from compare import measure,audit,require
from frames import visible
import abi
def typekeys(s):return ';'.join('k'+str(ord(c)) for c in s)
actions={'Q013':'k49','Q002':'k27;k13;k27;k13','Q003':typekeys('\x1bB:\\IN.TXT\r\r\x1bB:\\OUT.TXT\r\r'),'Q007':'k32'}
def sweep():
    folder=Path(tempfile.mkdtemp(dir=build,prefix='matrix-'))
    print(folder)
    results=[]
    identity=sha(runner.read_bytes())
    for q in range(14):
        name=f'Q{q:03}'
        for cap in (384,640):
            rec={'case':name,'capacityKiB':cap}
            results.append(rec)
            try:
                w=run(name,cap,actions.get(name,''),dual=q in (4,5,8,9,11))
                rec['path']=w.name
                meta,a=measure(w)
                require(meta['runner']==identity,'host executable changed')
                require(meta['exit']==0,'nonzero runner exit')
                if q not in (4,5,8,9,11):require('stop 1 code 0 detail 0 ' in meta['last'],'guest did not terminate normally')
                rec.update(issues=a['issues'],notes=a['notes'],raw=meta['raw'],exe=meta['exe'],runner=meta['runner'])
                if q in (4,5,8,9,11):
                    raw=(w/'second.txt').read_bytes()
                    b=audit(raw)
                    rec.update(second=sha(raw),peerNotes=b['notes'])
                    require(b['case']==name,'second file case')
                    rec['issues'].extend(b['issues'])
                    if q in (9,11):
                        require(a['notes'][0]['role']==0 and b['notes'][0]['role']==1,'wrong role')
                        require('close-child ' in (w/'trace.log').read_text() and 'recovered ' in meta['last'],'barrier')
                    if q==8:
                        require(a['notes'][0]['role']==0 and b['notes'][0]['role']==1,'wrong role')
                        require('before-B ' in (w/'trace.log').read_text() and 'after-B ' in meta['last'],'barrier')
                    if q==4:
                        require(a['notes'][0]['instance']==0,'first instance')
                        if b['notes'][0]['instance']!=1:rec['issues'].append('Peer hPrevInstance absent')
                    if q==5:
                        require(a['notes'][0]['role']==0 and b['notes'][0]['role']==1,'wrong role')
                        require('close-A ' in (w/'trace.log').read_text() and 'paint-B ' in meta['last'],'barrier')
                if q==1:
                    rec['verifiedGates']=dict(abi.check((w/'trace.log').read_text().splitlines()))
                if q==3:
                    require(extract((w/'exchange.img').read_bytes(),'OUT.TXT')==TEXT,'saved output')
                if q==7:
                    rec['client']=visible((w/'client.msb').read_bytes())
                    require(rec['client']['different']==0,'client raster')
                if cap==640:
                    for key in ['raw','exe','runner','second']:
                        if rec.get(key)!=results[-2].get(key):rec['issues'].append(key+' differs across capacities')
                rec['status']='divergent' if rec['issues'] else 'host assertions passed'
            except (ValueError,KeyError,OSError) as e:rec.update(status='blocked',reason=str(e))
            (folder/'summary.json').write_text(json.dumps(results,indent=2))
    for r in results:print(r['case'],r['capacityKiB'],r['status'],r.get('reason',r.get('issues')))
    require(sha(runner.read_bytes())==identity,'runner changed')
    (folder/runner.name).write_bytes(runner.read_bytes())
    for f in ('host-inputs.json','compile.txt'):
        (folder/f).write_bytes((build/f).read_bytes())
    print(folder.name)
    return max({'blocked':2,'divergent':1,'host assertions passed':0}[r['status']] for r in results)
if __name__=='__main__':sys.exit(sweep())
