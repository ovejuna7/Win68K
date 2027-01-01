"""Merge host and machine evidence against the pinned Wine inventory."""
import argparse,csv,re,sys
from collections import Counter, defaultdict
from pathlib import Path
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'scripts'))
from check_win16_exports import check

# Only credit specific effects observed by the assertions, never the whole trace.
observed={
    'server':'MESSAGEBOX',
    'click':'DEFWINDOWPROC INITTASK INITAPP POSTQUITMESSAGE BEGINPAINT ENDPAINT CREATEWINDOW SHOWWINDOW REGISTERCLASS GETMESSAGE DISPATCHMESSAGE INVALIDATERECT _WSPRINTF TEXTOUT',
    'zoom':'LOADSTRING GETMENU SETCAPTURE RELEASECAPTURE DIALOGBOX ENDDIALOG DIALOGBOXPARAM GETWINDOWLONG SETWINDOWLONG BITBLT STRETCHBLT SELECTOBJECT CREATECOMPATIBLEBITMAP CREATECOMPATIBLEDC',
    'lab':'GLOBALALLOC GLOBALREALLOC GLOBALFREE GLOBALLOCK GLOBALUNLOCK GETPROCADDRESS _LCLOSE _LOPEN LSTRCPY LOADLIBRARY FREELIBRARY SETTIMER KILLTIMER DESTROYWINDOW GETDLGITEMTEXT SENDMESSAGE UPDATEWINDOW LSTRCMP _LCREAT _LWRITE _HREAD _HWRITE'
}

# Record limited observations without promoting identity thunks or
# single-configuration fallbacks to behavior coverage.
deferred={
    'WINHELP':'No help viewer installed.',
    'LOCKSEGMENT':'Resident image only.',
    'UNLOCKSEGMENT':'Resident image only.',
    'MAKEPROCINSTANCE':'Identity thunk only. Needs instance DS switching.',
    'FREEPROCINSTANCE':'No owned instance thunk to release yet.',
    'GETINSTANCEDATA':'Only verifies the current instance. Requires cross-instance copying.',
    'ISDBCSLEADBYTE':'Single-byte character set only. No lead-byte tables.',
    'ISROMMODULE':'No ROM module database.',
    'ISSHAREDSELECTOR':'No shared segment ownership.',
    'GETPHYSICALFONTHANDLE':'No physical font driver.'
}

def dependency(module,name):
    if name.startswith('WNET') or name=='NETBIOSCALL': return 'Network redirector and transport'
    if 'COMM' in name: return 'Serial device and event backend'
    if 'SPOOL' in name or name.endswith('DOC') or name.endswith('JOB') or name in ('STARTPAGE','ENDPAGE','ESCAPE'):
        return 'Print driver and spooler'
    if 'META' in name: return 'Metafile recording and playback'
    if 'FONT' in name or 'GLYPH' in name or name.startswith('ENGINE'): return 'Font manager and rasterizer'
    if 'MDI' in name or 'DIALOG' in name or 'CHILD' in name: return 'Multiple windows per task and modeless routing'
    if 'HOOK' in name or 'DEBUG' in name: return 'Hook ownership and nested callback dispatch'
    if name.startswith('DM'): return 'Display driver entry points'
    if 'WINOLDAP' in name or 'EMS' in name or 'A20' in name: return 'DOS virtual machine and device state'
    if name.startswith('__'): return 'Audit exported data versus callable gate'
    return {'KERNEL':'Module and task services','USER':'Window manager and event dispatch','GDI':'Device contexts and drawing'}[module]

def merge(observations,gates,dest=None):
    specs,bindings=check()
    first=dict(list(bindings.items())[:21])
    seed={}
    for k,(kind,name,args,aliases) in specs.items():
        label,size=first.get(k,('',''))
        seed[k]=dict(module=k[0],ordinal=str(k[1]),wine_kind=kind,
                     reference_names='|'.join([name]+aliases),alpha8_binding=label,
                     alpha8_argument_bytes_field=str(size),state='unbound',
                     behavior_evidence='unassessed',next_action='')
    if dest is None: dest=root/'out/m82/wine-ledger.csv'
    dest.parent.mkdir(parents=True,exist_ok=True)
    data={k:dict(r) for k,r in seed.items()}
    if dest.exists():
        with dest.open(newline='',encoding='utf-8') as file:
            rows=list(csv.DictReader(file))
        data={(r['module'],int(r['ordinal'])):r for r in rows}
        if len(rows)!=len(seed) or data.keys()!=seed.keys():
            raise ValueError('Changed Wine inventory or duplicate key')
    c=(root/'src/x86/win16.c').read_text()
    services={(m,int(o)):s for m,s,o in re.findall(r'\{"(\w+)","(\w+)",(\d+),\d+\}',c)}
    names=re.findall(r'\bW_(\w+)',(root/'src/x86/ne.h').read_text().split(',NE_APIS')[0])
    if names!=list(services.values())[21:] or len(services)>1024: raise ValueError('Service ID mismatch')
    traces=defaultdict(list)
    if gates:
        lines=[line.split() for line in gates.read_text().splitlines()]
        if not all(lines) or [line[0] for line in lines]!=['server','zoom','lab','click']: raise ValueError('Incomplete traces')
        order=list(services)
        for workload,*ids in lines:
            if not ids or len(ids)!=len(set(ids)): raise ValueError('Invalid trace')
            for token in ids:
                if not 0<=int(token)<len(order): raise ValueError('Bad service ID')
                traces[order[int(token)]].append(workload)
            if set(observed[workload].split())-{services[order[int(token)]] for token in ids}:
                raise ValueError('Missing expected service in '+workload)
    evidence={}
    for file in observations:
        text=file.read_text(encoding='utf-8',errors='replace')
        if 'PASS service assertions complete' not in text: raise ValueError("Incomplete host results")
        for mod,num,test in re.findall(r'VERIFIED (KERNEL|USER|GDI) (\d+) (\S+)',text):
            key=mod,int(num)
            if key not in services: raise ValueError(key)
            evidence[key]=test
    for k,r in data.items():
        if r['reference_names']!=seed[k]['reference_names']: raise ValueError(k)
        for col in ('backend','test_id','limitations','dependency','internal','conditional','alias','enhanced'):
            r.setdefault(col,'unknown' if col in ('internal','conditional','enhanced') else '')
        r['binding']=services.get(k,'')
        if not r['alias']: r['alias']='yes' if '|' in r['reference_names'] else 'no'
        r.setdefault('mame_workloads','')
        r.setdefault('host_test','')
        if k in evidence: r['host_test']=evidence[k]
        if gates: r['mame_workloads']='|'.join(traces[k])
        if not r['behavior_evidence']: r['behavior_evidence']='unassessed'
        if not r['next_action']: r['next_action']='Review contract and add failing probe'
        if r['state']=='bound-unassessed': r['state']='diagnostic'
        if r['binding'] and r['state']=='unbound': r['state']='diagnostic'
        if not r['binding'] and r['state']!='unbound': raise ValueError(f'Review removed service {k}')
        if r['binding'] in deferred and r['state']!='implemented':
            r['state']='diagnostic'
            r['behavior_evidence']='unassessed'
            r['limitations']=deferred[r['binding']]
            r['test_id']=''
            r['next_action']='Implement missing semantics and add positive and negative checks'
            r['backend']=''
            continue
        if r['state']=='unbound' and not r['dependency']:
            r['dependency']=dependency(k[0],r['reference_names'].split('|')[0])
            r['next_action']='Review contract and add failing probe for '+r['dependency']
        if k in evidence and r['behavior_evidence'] in ('unassessed','host behavior'):
            if r['state']=='diagnostic': r['state']='partial'
            r['backend']='native C'
            r['behavior_evidence']='host behavior'
            r['test_id']=evidence[k]
            if r['binding']=='DIRECTRESALLOC':
                r['limitations']='Movable global block for current instance. No cross-module ownership transfer.'
                r['next_action']='Check resource owner lifetime at module release.'
            elif r['binding'] in ('SETWINDOWSHOOK','UNHOOKWINDOWSHOOK','DEFHOOKPROC'):
                r['limitations']='Q008 same-image keyboard hooks, explicit message filters and Q013 keyboard journal. No unrelated module chains or mouse journal.'
                r['next_action']='Verify keyboard and mouse delivery between unrelated applications.'
            elif r['binding'] in ('LOADICONHANDLER','DRAWICON'):
                r['limitations']='Dynamic indexed DIB masks, monochrome rendering. No legacy 2.x format, stock or group rendering.'
                r['next_action']='Check palettes and owner lifetime across module unload.'
            elif r['binding']=='SHOWSCROLLBAR':
                r['limitations']='Single root style bits, control visibility and custom child geometry.'
                r['next_action']='Verify nonclient rendering and hit tests on the desktop.'
            elif r['binding'] in ('EXITWINDOWS','TRACKPOPUPMENU'):
                r['limitations']='Single guest session veto and end, standalone popup selection and cancellation. No system reboot or nested menus.'
                r['next_action']='Exercise multiple windows, vetoes and menu tracking on real applications.'
            elif r['binding'] in ('ENUMTASKWINDOWS','CALLMSGFILTER'):
                r['limitations']='Current task root enumeration and explicit WH_MSGFILTER dispatch. No foreign HWND namespace.'
                r['next_action']='Test cross-task enumeration and system filter order.'
            elif r['binding']=='LOCALSHRINK':
                r['limitations']='Q010. Automatic and leaf DLL heaps. No discard notifications or Windows arena overhead.'
                r['next_action']='Compare exact heap extent rounding, discard and DLL regrowth.'
            elif evidence[k]=='winexec':
                r['limitations']='Desktop Win16 NE tasks only. Bounded command, two slots, current drive, implicit EXE and explicit path.'
                r['next_action']='Check search order, additional show modes and command-line truncation against reference Windows.'
            elif evidence[k]=='deferred-children':
                if r['binding']=='SCROLLWINDOW':
                    r['limitations']='Custom child client only. No update region or scrolling descendants.'
                elif 'DEFERWINDOWPOS' in r['binding']:
                    r['limitations']='One child batch, geometry and visibility. Asynchronous size/paint. No Z order.'
                else:
                    r['limitations']='Child control ID round trip. Extra storage limited to 8 bytes.'
            elif evidence[k]=='menu-clipboard' and 'CLIPBOARD' in r['binding']:
                r['limitations']='Shared native CF_TEXT, lazy guest copy until close. Bitmap local. No delayed rendering.'
                r['next_action']='Verify competing opens, ownership and delayed rendering. See retail_tasks.lua for text.'
            elif evidence[k] in ('single-window','dos-registers'):
                r['limitations']='Single top-level window and Close system command' if evidence[k]=='single-window' else 'Register-only subset, protected attributes query, synthetic epoch'
            elif not r['limitations']: r['limitations']='Bounded Win16 subset, see docs/M82-PROGRESS.md'
            if r['next_action'].startswith('Review contract'): r['next_action']='Compare edge cases with retail and verify on SE/30'
        machines=[w for w in traces[k] if r['binding'] in observed[w].split()]
        if machines and r['behavior_evidence'] in ('unassessed','host behavior','MAME behavior'):
            if r['state']=='diagnostic': r['state']='partial'
            r['backend']='native C'
            r['behavior_evidence']='MAME behavior'
            r['test_id']='m82.lua/'+'+'.join(machines)
            if not r['limitations']: r['limitations']='Only exercised path, see docs/M82-PROGRESS.md'
            if r['next_action'].startswith(('Review contract','Compare edge')): r['next_action']='Check edge cases against retail installation'
    print('Host checked',sum(bool(r['host_test']) for r in data.values()),'MAME observed',sum(bool(r['mame_workloads']) for r in data.values()))
    print(Counter(r['behavior_evidence'] for r in data.values()))
    for mod in ('KERNEL','USER','GDI'):
        print(mod,Counter(r['state'] for (m,_),r in data.items() if m==mod))
    tmp=dest.with_suffix('.tmp')
    with tmp.open('w',newline='',encoding='utf-8') as f:
        w=csv.DictWriter(f,list(next(iter(data.values()))))
        w.writeheader()
        w.writerows(data.values())
    tmp.replace(dest)
    print('Outside baseline:',[k for k in services if k not in data])
if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('logs',nargs='*',type=Path)
    parser.add_argument('--gates',type=Path)
    args=parser.parse_args()
    merge(args.logs,args.gates)
