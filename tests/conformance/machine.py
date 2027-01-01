"""Run original QW1 probes on disposable MAME media. Never launch a reference VM."""
import argparse, shutil
import json,re,sys,tempfile,subprocess,struct
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from build import build,root,here,sha
sys.path.insert(0,str(root/'scripts'))
from se30_layout import L,unpack
from media import make,extract,TEXT
from compare import require,audit,compare,measure
from frames import visible,q007_pair

def task_fields(work):
    """Target ABI only. The host's PC structure has different pointer widths."""
    tools=root/'local/tools/gcc/m68k-elf/bin'
    values=dict(cap='offsetof(PC,capacity)',workspace='offsetof(PC,ne.workspace_size)',
                frontier='offsetof(PC,ne.arena)',compact='COMPACT_RAM',
                small='RAM',full='FULL_RAM',pcbytes='sizeof(PC)')
    source='#include <stddef.h>\n#include "pc.h"\n'+''.join(
        f'char measure_{name}[1+({expr})];\n' for name,expr in values.items())
    obj=work/'task.o'
    subprocess.run([tools/'m68k-elf-gcc.exe','-m68030','-ffreestanding','-msoft-float',
        '-DM7_FAST','-Isrc/core','-Isrc/x86','-Isrc/dos','-Isrc/winfile','-x','c','-c',
        '-','-o',obj],input=source,text=True,cwd=root,check=True)
    dump=subprocess.check_output([tools/'m68k-elf-nm.exe','-S',obj],text=True)
    fields=dict(guest=L.GUEST,peer=L.PEER,globals=L.GLOBALS,
                expanded=L.EXPANDED,large_end=L.LARGE_END)
    for key in values:
        size,=re.findall(r'^\w+ (\w+) B measure_'+key+r'$',dump,re.M)
        fields[key]=int(size,16)-1
    return fields

def layout(out):
    elf=out/'kernel.elf'
    before=sha(elf.read_bytes())
    nm=root/'local/tools/gcc/m68k-elf/bin/m68k-elf-nm.exe'
    symbols=subprocess.check_output([nm,'-S',elf],text=True)
    boot=(out/'Win68K-Desktop.dsk').read_bytes()
    kernel=(out/'kernel.bin').read_bytes()
    require(before==sha(elf.read_bytes()) and boot[L.BOOT_BYTES:L.BOOT_BYTES+len(kernel)]==kernel and
            len(boot)==1474560 and boot[L.MAP*512:L.MAP*512+4]==b'W6R1','inconsistent target input')
    # Match ELF code & initialized data with bytes actually booted.
    b=elf.read_bytes()
    require(b[:6]==b'\x7fELF\x01\x02','ELF32 BE')
    off=struct.unpack_from('>I',b,28)[0]
    step,n=struct.unpack_from('>HH',b,42)
    matched=0
    for i in range(n):
        typ,p,v,_,length=struct.unpack_from('>5I',b,off+step*i)
        if typ==1 and length and L.KERNEL<=v<L.KERNEL+L.TRANSFER:
            k=v-L.KERNEL
            require(b[p:p+length]==kernel[k:k+length],'ELF mismatch')
            matched+=length
    require(matched>=len(kernel)-32,'insufficient code identity')
    # Refuse to sample RAM through an ELF for a different desktop.
    disk=unpack(boot)
    start=(L.HEADER+1)*512
    addr,finish=map(lambda name:int(re.search(r'^([a-fA-F0-9]+) \w '+name+r'$',symbols,re.M)[1],16),
                    ('__desk','__desk_end'))
    desk=(out/'desktop.bin').read_bytes()
    require(addr==L.DESKTOP and finish==addr+len(desk)<=L.RESERVED and
            disk[start:start+len(desk)]==desk,'desktop drift')
    found={'first':L.EXCHANGE,'last':L.SECTORS-1,'slots':L.SLOTS}
    for name,size in [('blocks',L.SLOTS*512),('index_map',L.SECTORS*2),('ram_only',4),('instances',8)]:
        hits=re.findall(r'^([a-fA-F0-9]+) ([a-fA-F0-9]+) [bB] '+name+'$',symbols,re.M)
        require(len(hits)==1 and int(hits[0][1],16)==size,'unknown layout '+name)
        addr=int(hits[0][0],16)
        require(L.GLOBALS<=addr<=L.NATIVE-size,'address outside BSS')
        found[name]=addr
    return found,dict(elf=before,boot=sha(boot),kernel=sha(kernel),driver=sha((root/'tests/m4.lua').read_bytes()))
ACTIONS={
 'Q013':['record 1','play 2','stop'],
 'Q012':['invalid hook type'],
 'Q010':['local heap shrink'],
 'Q000':['transport'], 'Q001':['twelve memory copies'], 'Q002':['cancel','accept System','hook cancel','hook accept System'],
 'Q003':['cancel open','type B:\\IN.TXT enter','enter','cancel save','type B:\\OUT.TXT enter','enter'],
 'Q004':['start W','wait report A','start B','wait report B','close A'],
 'Q005':['start A','start B','wait both timers','space A','wait A exit','space B','wait timer repaint B exit'],
 'Q006':['ten heap cycles'],'Q007':['wait paint','capture client','space'],
 'Q008':['start A','start B','1 B','123 A','wait A exit','4 B'],
 'Q011':['start parent','wait for child','2 parent','3 child','wait child exit','4 parent'],
 'Q009':['start parent','wait for child','2 parent','3 child','wait child exit','4 parent']}

def observations(folder,case):
    image=(folder/'exchange.img').read_bytes()
    result=[]
    for role in range(2 if case in ('Q004','Q005','Q008','Q009','Q011') else 1):
        report=audit(extract(image,case+('B' if role else '')+'.TXT'))
        require(report['case']==case and not report['issues'],str(report['issues']))
        if case in ('Q004','Q005','Q008','Q009','Q011'):
            key='instance' if case=='Q004' else 'role'
            require(report['notes'][0][key]==role,'wrong instance')
        result.append(report)
    if case=='Q003':
        for file in ('IN.TXT','OUT.TXT'):
            require(extract(image,file)==TEXT,'file persistence')
    return result

def assess(w,case,reports,ref):
    result=dict(reports=reports)
    if ref:
        paired=compare(ref,w)
        result['paired']=paired
        require(paired['status']!='divergent',str(paired))
        baseline=observations(ref,case)
        if case=='Q002':
            # Font inventory affects LOGFONT and nFontType, never the owner
            # focus contract, modal result, hook order or caller stack.
            def events(report):
                return [(tag,fields,sequence) for tag,fields,_,sequence in report['observations']]
            require(events(baseline[0])==events(reports[0]),'dialog sequence divergence')
            result['focusAndHooks']='matched'
            result['fontDifferences']=[]
            fields=('height','width','escapement','orientation','weight','italic','underline',
                    'strikeout','charset','outputPrecision','clipPrecision','quality','pitchAndFamily')
            for original,actual in zip(baseline[0]['observations'],reports[0]['observations']):
                if original[2] is None:continue
                def selected(row):
                    buf=bytes.fromhex(row[2])
                    values=struct.unpack_from('>HH',buf)+struct.unpack_from('<5h8B',buf,4)
                    return dict(zip(('points','type')+fields,values),face=buf[22:].hex())
                left,right=selected(original),selected(actual)
                result['fontDifferences'].append({k:[v,right[k]] for k,v in left.items() if v!=right[k]})
        if case in ('Q004','Q005','Q008','Q009','Q011'):
            require(all(a['observations']==b['observations'] for a,b in zip(baseline,reports)),'instance divergence')
            result['bothReports']='matched'
    if case=='Q007':
        data=(w/'screen.msb').read_bytes()
        result['frameHash']=sha(data)
        result['oracle']=visible(data,(44,55))
        require(not result['oracle']['different'],'target frame')
        if ref:
            windows=(ref/'visible.ppm').read_bytes()
            result['referenceFrameHash']=sha(windows)
            result['screen']=q007_pair(windows,data)
            require(not result['screen']['different'],'frame divergence')
    return result

def replay(w,ref,out):
    """Recheck existing evidence without trusting the saved verdict or writing to the run."""
    meta,_=measure(w)
    case=meta['case']
    pin=layout(out)[1]
    require(meta['targetPin']==pin and meta['build']==sha((w/'boot.dsk').read_bytes())==pin['boot'],'desktop drift')
    require(meta['capture']==sha((w/'m7.lua').read_bytes())==sha((here/'capture.lua').read_bytes()),'capture drift')
    require(meta['actionHash']==sha(json.dumps(ACTIONS[case]).encode()),'actions drift')
    require(meta['exe']==sha((build/(case+'.exe')).read_bytes()),'probe drift')
    result=assess(w,case,observations(w,case),ref)
    saved=json.loads((w/'result.json').read_text())
    for k in ('frameHash','referenceFrameHash'):
        if k in saved:require(saved[k]==result[k],'changed '+k)
    return dict(case=case,ram=meta['ramMiB'],build=meta['build'],target=w.name,
                reference=ref.parent.name,**result)

def run(case,ram,out,ref=None):
    addresses,pin=layout(out)
    exe=(build/(case+'.exe')).read_bytes()
    actions=json.dumps(ACTIONS[case]).encode()
    if ref:
        meta,_=measure(ref)
        require(meta['case']==case and meta['kind']=='windows-reference','reference case')
        disk=(ref/'input.img').read_bytes()
        require(sha(disk)==meta['input'] and sha(actions)==meta['actionHash'],'reference input')
    else:
        extra={'BROKEN.EXE':b'MZ'} if case=='Q011' else {}
        disk=make({case+'.EXE':exe,'IN.TXT':TEXT,**extra})
    require(extract(disk,case+'.EXE')==exe,'different probe')
    w=Path(tempfile.mkdtemp(prefix=case+'-'+str(ram)+'M-',dir=build))
    print(w,flush=True)
    for name,data in [('input.img',disk),('input.dsk',disk),('probe.exe',exe),('actions.json',actions)]:
        (w/name).write_bytes(data)
    shutil.copyfile(out/'Win68K-Desktop.dsk',w/'boot.dsk')
    for name in ('boot.dsk','input.dsk'):(w/name).chmod(0o444)
    (w/'phase.txt').write_bytes(b'm7\n')
    if case in ('Q004','Q005','Q008','Q009','Q011'):addresses.update(task_fields(w))
    (w/'layout.lua').write_text('return {name="'+case+'",'+','.join(f'{k}=0x{v:x}' for k,v in addresses.items())+'}\n')
    shutil.copyfile(here/'capture.lua',w/'m7.lua')
    cmd=[str(root/'local/tools/mame/mame.exe'),'macse30','-noreadconfig','-numprocessors','2',
         '-ramsize',str(ram)+'M','-skip_gameinfo','-rompath',str(root/'local/roms'),'-mouse',
         '-video','none','-sound','none','-nothrottle','-seconds_to_run','300','-autoboot_delay','1',
         '-autoboot_script',str(root/'tests/m4.lua'),'-snapview','native','-flop1','boot.dsk']
    with (w/'console.log').open('xb') as log:
        proc=subprocess.run(cmd,cwd=w,stdout=log,stderr=subprocess.STDOUT,timeout=170)
    log=(w/'console.log').read_bytes()
    if (proc.returncode&0xffffffff) in (0xc0000005,0xc0000374) and b'FAIL' not in log:
        raise ChildProcessError(f'MAME host exit 0x{proc.returncode&0xffffffff:08x}')
    require(proc.returncode==0 and b'FAIL' not in log and
            re.search(rb'Q-END\s+'+case.encode()+rb'\s+\d+\s+1\s+\d+\s+0\s+0\b',log),'machine exit')
    require(layout(out)[1]==pin and sha((w/'boot.dsk').read_bytes())==pin['boot'] and
            (w/'input.dsk').read_bytes()==disk,'media drift')
    reports=observations(w,case)
    image=(w/'exchange.img').read_bytes()
    raw=extract(image,case+'.TXT')
    (w/'raw.txt').write_bytes(raw)
    identity=dict(kind='win68k-mame',case=case,complete=True,machine='macse30',ramMiB=ram,
        build=pin['boot'],emulator=sha(Path(cmd[0]).read_bytes()),version=reports[0]['version'],
        mode='standard',display='mono 512x342',locale='enu',fonts='System',resources='default',
        command=cmd,runID=w.name,fresh=True,exit=0,exe=sha(exe),input=sha(disk),actionHash=sha(actions),
        raw=sha(raw),output=sha(image),console=sha(log),targetPin=pin,capture=sha((w/'m7.lua').read_bytes()))
    (w/'run.json').write_text(json.dumps(identity,indent=2))
    result=assess(w,case,reports,ref)
    (w/'result.json').write_text(json.dumps(result,indent=2))
    print('PASS target',case,ram,'reference',result.get('paired',{}).get('status','absent'),flush=True)

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--case',choices=ACTIONS,action='append')
    parser.add_argument('--ram',choices=[4,128],type=int,action='append')
    parser.add_argument('--image-dir',type=Path,default=root/'out/se30')
    parser.add_argument('--reference',type=Path,help='One sealed reference directory for one named case')
    parser.add_argument('--replay',type=Path,help='Recheck an existing MAME run against --reference without booting')
    args=parser.parse_args()
    if args.replay:
        if not args.reference or args.case or args.ram:parser.error('replay takes --reference and optional --image-dir')
        print(json.dumps(replay(args.replay,args.reference,args.image_dir.resolve()),indent=2))
        sys.exit(0)
    if args.reference and len(args.case or [])!=1:parser.error('choose exactly one case with --reference')
    for case in args.case or ACTIONS:
        for ram in args.ram or [4,128]:
            for attempt in range(3):
                try:
                    run(case,ram,args.image_dir.resolve(),args.reference)
                    break
                except ChildProcessError as exc:
                    if attempt==2:raise
                    print('New attempt after',exc,flush=True)
