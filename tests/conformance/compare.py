"""QW1 independent checks and strict two-machine comparison. Standard library only."""
from pathlib import Path
import sys,re,json,struct
sys.path.insert(0,str(Path(__file__).resolve().parent))
from build import sha
from media import TEXT,extract

def require(ok,detail):
    if not ok:raise ValueError(detail)
def checksum(raw):
    n=0
    for b in raw:n=(n*31+b)&65535
    return n
def decode(raw):
    require(30<len(raw)<=4096 and raw.endswith(b'\r\n'),'length/terminator')
    lines=raw[:-2].split(b'\r\n')
    require(all(re.fullmatch(rb'[A-Z](?:[0-9A-F]{2})+',s) for s in lines),'record grammar')
    require(len(lines[-1])==9 and lines[-1][:1]==b'Z','trailer')
    body=raw[:-11]
    require(lines[-1]==f'Z{len(body):04X}{checksum(body):04X}'.encode(),'size/checksum')
    require(len(lines[0])==17 and lines[0][:5]==b'Q0001','header')
    q,ver,flags=struct.unpack('>HHH',bytes.fromhex(lines[0][5:].decode()))
    return q,ver,flags,[(chr(s[0]),bytes.fromhex(s[1:].decode())) for s in lines[1:-1]]
def srcbit(x,y):
    return (1^(x&1)^(y&1)) ^ int(x//8==y%8 and x%8==7-y%8)
def expected(k,x,y):
    left=(16,13,16)[k]
    inside=left<=x<left+32 and 4<=y<12 and (k!=2 or (20<=x<36 and 5<=y<10))
    if inside:return srcbit(x-left+8,y-2),True
    return ((57+37*(8*y+x//8))>>(7-x%8))&1,False
def pixels(data,k):
    require(len(data)==128,'bitmap length')
    first=None;changed=outside=0
    for y in range(16):
        for x in range(64):
            bit=(data[8*y+x//8]>>(7-x%8))&1
            want,inside=expected(k,x,y)
            if bit!=want:
                changed+=1;outside+=int(not inside)
                if first is None:first=(x,y,want,bit)
    if first:return dict(first_xy_expected_actual=first,different=changed,outside=outside)
def audit(raw):
    q,ver,flags,rows=decode(raw)
    issues=[];notes=[];normalized=[]
    def check(ok,detail):
        if not ok:issues.append(detail)
    def layout(tags):
        require(''.join(t for t,_ in rows)==tags,'missing, duplicate or out-of-order records')
    def exact(i,b):
        check(rows[i][1]==b,f'row {i} expected {b.hex()} observed {rows[i][1].hex()}')
    if q==0:
        layout('T');exact(0,b'\x12\x34')
    elif q==1:
        layout('B'*12)
        for i,(_,r) in enumerate(rows):
            require(len(r)==142 and r[0]==i,'bitmap frame/index')
            for field,val,want in zip(('setup','clip','return','restored','read','guards','freed','SP','DS'),
                    struct.unpack('>BBBBIBBHB',r[1:14]),(0,2 if i%3==2 else 0,1,3,128,1,15,0,1)):
                check(val==want,dict(iteration=i,field=field,expected=want,actual=val))
            fault=pixels(r[14:],i%3)
            if fault:issues.append(dict(iteration=i,**fault))
    elif q in (2,3):
        layout('FFFF' if q==2 else 'OOOOOO')
        for i,(tag,r) in enumerate(rows):
            require(len(r)>=18 and r[0]==i,'dialog index/length')
            ok,err,focus,guard,sp,ds=struct.unpack('>BIBBHB',r[1:11])
            want=int(i%2==1 if q==2 else i%3==2)
            wanted_error=0x3003 if q==3 and i%3==1 else 0
            check((ok,err,focus,guard,sp,ds)==(want,wanted_error,1,1,0,1),
                  f'dialog {i} ok/error/focus/guard/SP/DS {ok}/{err:08X}/{focus}/{guard}/{sp}/{ds}')
            if q==2:
                hooks,focus_events,points,kind=struct.unpack('>BBHH',r[11:17])
                require(len(r)==67+2*(hooks+focus_events),'LOGFONT/event length')
                events=[v[0] for v in struct.iter_unpack('>H',r[67:])]
                sequence=[e for e in events if e not in (7,8)]
                check(sequence==([] if i<2 else [0x8110,0x4001 if ok else 0x4002,0x8002]) and
                      hooks==len(sequence),f'font {i} hook order')
                check(events==([8,7] if i<2 else [8,0x8110,0x4001 if ok else 0x4002,7,0x8002]),
                      f'font {i} owner focus sequence')
                lf=r[17:67];face=lf[18:].split(b'\0')[0]
                check(b'\0' in lf[18:],'unterminated face')
                if ok:check(bool(face) and points>0,'font selection empty')
                notes.append(dict(font=i,hooks=hooks,events=events,points=points,kind=kind,face=face.hex(),
                                  height=struct.unpack_from('<h',lf)[0]))
                normalized.append([tag,r[:13].hex(),(r[13:35]+face).hex() if ok else None,events])
            else:
                off,ext,io,n=struct.unpack('>HHBH',r[11:18])
                cap=8 if i%3==1 else 64
                require(len(r)==18+cap+32+min(n,64),'file row length')
                buf=r[18:18+cap];title=r[18+cap:50+cap];payload=r[50+cap:]
                leaf=b'IN.TXT' if i<3 else b'OUT.TXT'
                path=b'B:\\'+leaf
                if want:
                    check(buf.startswith(path+b'\0') and title.startswith(leaf+b'\0'),f'path/title {i}')
                    check((off,ext,io,n,payload)==(3,path.index(b'.')+1,12 if i<3 else 15,len(TEXT),TEXT),f'offsets or bytes {i}')
                if cap==8:
                    check(buf==struct.pack('<H',len(path))+b'\0'+b'\xa5'*5 and
                          (off,ext,io,n)==(3,path.index(b'.')+1,0,0) and title.startswith(leaf+b'\0'),
                          f'short buffer, title or offsets {i}')
                if cap==8:notes.append(dict(dialog=i,short_prefix=buf[:2].hex(),expected_win31_length=len(path)))
                normalized.append([tag,r[:11].hex(),r[11:18].hex() if ok else None,
                    buf.split(b'\0')[0].hex() if ok else buf[:2].hex() if cap==8 else None,
                    title.split(b'\0')[0].hex() if ok else None,payload.hex()])
    elif q==4:
        layout('I'+'EELLR'*10)
        require(len(rows[0][1])==5 and rows[0][1][0] in (0,1),'instance')
        role=rows[0][1][0]
        exact(0,bytes.fromhex('0100021111' if role else '0000000000'))
        mark=0x2222 if role else 0x1111
        for j in range(10):
            for k in (0,1):
                exact(1+j*5+k,struct.pack('>BBHHHIB',4*j+k,k+1,mark,0x407+k,(0x1234,0x5678)[k],(0x11223344,0x6543210a)[k],1))
                exact(3+j*5+k,struct.pack('>BBHIHB',4*j+2+k,2-k,mark,0x76540000|mark,0,1))
            exact(5+j*5,struct.pack('>BIHBB',j,0x76540000|mark,0,1,0))
        notes.append(dict(instance=role))
    elif q==5:
        require(rows and rows[0][1] in (b'\0',b'\1'),'role')
        role=rows[0][1][0]
        layout('ITCPX' if role else 'ITCX')
        exact(1,b'\0\7');exact(2,b'\1')
        if role:exact(3,b'\1')
        x=rows[-1][1]
        require(len(x)==16,'exit length')
        ticks,paints=struct.unpack('>HH',x[-4:])
        check(x[:-4]==struct.pack('>BBHHHBHB',1,1,0,0,1,role,0,1) and ticks>=1+role and paints>=1+role,'task lifetime')
        notes.append(dict(ticks=ticks,paints=paints,role=role))
        normalized=[(t,b.hex() if t!='X' else b[:-4].hex()) for t,b in rows]
    elif q==6:
        layout('M'*10)
        for i in range(10):exact(i,bytes([i,255,0,0,1]))
    elif q==7:
        layout('V')
        require(len(rows[0][1])==4,'visible length')
        paints,failed=struct.unpack('>HH',rows[0][1])
        check(paints>0 and not failed,'paint or cleanup')
        notes.append(dict(paints=paints))
        normalized=[('V',failed)]
    elif q==8:
        require(rows and rows[0][1] in (b'\0',b'\1'),'hook role')
        role=rows[0][1][0]
        notes.append(dict(role=role))
        if role:
            layout('IBARAKX')
            exact(1,struct.pack('>HHH',0,49,1));exact(2,struct.pack('>HHH',0,49,1))
            exact(3,struct.pack('>I',1));exact(4,struct.pack('>HHH',0,52,1))
            exact(5,b'\x004')
        else:
            layout('INKBARBARKUKX')
            exact(1,b'\1\0');exact(2,b'\x000')
            for i,key in ((3,49),(6,50)):
                exact(i,struct.pack('>HHH',0,key,1))
                exact(i+1,struct.pack('>HHH',0,key,1))
                exact(i+2,struct.pack('>I',int(key==49)))
            exact(9,b'\x002');exact(10,b'\1\0\1');exact(11,b'\x003')
        exact(-1,struct.pack('>HHHB',1 if role else 3,0,0,1))
    elif q==9:
        require(rows and rows[0][1] in (b'\0\0',b'\1\1'),'launch role')
        role=rows[0][1][0]
        layout('ITKX' if role else 'IELKKX')
        # The Windows shell contributes a task. Compare the transition
        # relative to the parent, retaining all raw counts for inspection.
        tasks=int.from_bytes(rows[2][1][-2:],'big')
        check(tasks>=2,'child task missing')
        notes.append(dict(role=role,tasks=tasks))
        if role:
            exact(1,b'\1\0\1');exact(2,struct.pack('>HH',51,tasks))
        else:
            exact(1,struct.pack('>HH',2,2));exact(2,struct.pack('>BH',1,tasks))
            exact(3,struct.pack('>HH',50,tasks));exact(4,struct.pack('>HH',52,tasks-1))
        exact(-1,b'\0\0\1')
        normalized=[(t,b[:-2].hex(),int.from_bytes(b[-2:],'big')-tasks) if t in 'LK'
                    else (t,b.hex()) for t,b in rows]
    elif q==11:
        require(rows and rows[0][1] in (b'\0\0',b'\1\1'),'launch role/previous instance')
        role=rows[0][1][0]
        notes.append(dict(role=role))
        if role:
            layout('ITKX');exact(1,b'\1\0\1');exact(2,struct.pack('>HH',51,2))
        else:
            layout('IELFKKX');exact(1,struct.pack('>HHH',2,11,11))
            exact(2,b'\1\0\2');exact(3,b'\0\10')
            exact(4,struct.pack('>HH',50,2));exact(5,struct.pack('>HH',52,1))
        exact(-1,b'\0\0\1')
    elif q==13:
        layout('KRKSUKX')
        for i,key in ((0,48),(1,49),(2,49),(5,50)):exact(i,struct.pack('>H',key))
        exact(3,b'\1\1');exact(4,b'\1')
        exact(6,struct.pack('>HHHHB',1,1,1,0,1))
    elif q==12:
        layout('NN')
        for i in range(2):exact(i,struct.pack('>IB',0xffffffff,0))
    elif q==10:
        layout('DSSSPSSMFSSSSSASX')
        ds,app=struct.unpack('>HH',rows[0][1])
        check(ds!=0 and app!=0,'missing DGROUP')
        sizes=[]
        actions=[(0,65535),(0,512),(1,0),(0,0),(1,0),(0,0),(0,0),(1,4096),(1,4096),(0,0),(1,0)]
        for t,r in rows:
            if t!='S':continue
            sel,request,actual,delta,same=struct.unpack('>BHHHB',r)
            check((sel,request)==actions[len(sizes)] and not delta and same==1,'shrink ABI')
            sizes.append(actual)
        floor=sizes[0]
        check(512<=floor<=1024 and sizes[:6]==[floor]*6 and sizes[-2:]==[floor]*2,'automatic minimum')
        check(sizes[6]>=8192 and 4096<=sizes[7]==sizes[8]<sizes[6],'grow and trim')
        exact(4,b'\1\1\1');exact(7,b'\0\1\1');exact(8,b'\1\1');exact(14,b'\1\1');exact(16,b'\0\0\1')
        notes.append(dict(selector=ds,instance=app,extents=sizes))
        normalized=[(t,b.hex()) for t,b in rows if t!='D']
    else:raise ValueError('unknown case')
    return dict(case=f'Q{q:03}',version=f'{ver&255}.{ver>>8:02}',flags=flags,issues=issues,notes=notes,
                observations=normalized or [(t,b.hex()) for t,b in rows])
def measure(folder):
    meta=json.loads((folder/'run.json').read_text())
    raw=(folder/'raw.txt').read_bytes()
    require(meta['raw']==sha(raw),'raw evidence hash')
    a=audit(raw)
    require(a['case']==meta['case'],'wrong case')
    return meta,a
def compare(ref,target):
    rm,a=measure(ref);tm,b=measure(target)
    for m,path,obs in ((rm,ref,a),(tm,target,b)):
        for k in 'case machine ramMiB build version mode display locale fonts resources command runID input exe raw actionHash'.split():
            require(m.get(k),f'missing {k}')
        require(m.get('complete') is True and m.get('exit')==0 and m.get('fresh') is True,'no clean completion')
        for k,f in [('exe','probe.exe'),('input','input.img'),('actionHash','actions.json')]:
            require(m[k]==sha((path/f).read_bytes()),'changed '+f)
        if m['kind']=='win68k-mame':
            require(sha((path/'input.dsk').read_bytes())==m['input'],'changed target mount')
        require(extract((path/'input.img').read_bytes(),m['case']+'.EXE')==(path/'probe.exe').read_bytes(),'packaged EXE')
        require(m['version']==obs['version'] and m['mode']=='standard' and obs['flags']&0x30==0x10,'version/mode')
        require(sha((path/'exchange.img').read_bytes())==m['output'] and sha((path/'console.log').read_bytes())==m['console'],'evidence changed')
        if m['case']=='Q003':require(extract((path/'exchange.img').read_bytes(),'OUT.TXT')==TEXT,'persisted bytes')
        if m['case']=='Q003':require(extract((path/'exchange.img').read_bytes(),'IN.TXT')==TEXT,'fixture drift')
        result=m['case']+('B' if m.get('role')=='B' else '')+'.TXT'
        require(extract((path/'exchange.img').read_bytes(),result)==(path/'raw.txt').read_bytes(),'exchange mismatch')
    require(rm['kind']=='windows-reference' and tm['kind']=='win68k-mame','wrong evidence class')
    require(rm['version'] in ('3.10','3.11') and tm['machine']=='macse30' and tm['ramMiB'] in (4,128),'profile')
    require(rm['runID']!=tm['runID'],'duplicate run')
    for k in ('case','input','exe','actionHash','role'):
        require(rm.get(k)==tm.get(k),'different '+k)
    require(a['case']==b['case'],'different case')
    if a['case'] in ('Q002','Q003') and (rm['locale']!=tm['locale'] or
        (a['case']=='Q002' and rm['fonts']!=tm['fonts'])):
        return dict(status='unverified',reason='environment mismatch',reference=a['notes'],target=b['notes'],issues=[a['issues'],b['issues']])
    diff=next((i for i,(x,y) in enumerate(zip(a['observations'],b['observations'])) if x!=y),None)
    if diff is None and len(a['observations'])!=len(b['observations']):diff=min(len(a['observations']),len(b['observations']))
    status='divergent' if diff is not None else 'matched'
    if a['issues'] and diff is None:status='unverified'
    if b['issues'] and status=='matched':status='divergent'
    if status=='matched' and a['case'] in ('Q004','Q005','Q007'):status='unverified'
    return dict(case=a['case'],status=status,firstRow=diff,referenceIssues=a['issues'],targetIssues=b['issues'],
                version=rm['version'],targetRAM=tm['ramMiB'],referenceNotes=a['notes'],targetNotes=b['notes'],
                scope='per-file observations only, additional concurrency or presentation evidence required' if a['case'] in ('Q004','Q005','Q007','Q008','Q009','Q011') else 'observed fields only')
if __name__=='__main__':
    try:
        if len(sys.argv)==3:result=compare(*map(Path,sys.argv[1:]))
        elif len(sys.argv)==2:
            result=audit(Path(sys.argv[1]).read_bytes())
            result.pop('observations')
            result['status']='divergent' if result['issues'] else 'unverified'
            result['scope']='independent assertions only'
        else:raise ValueError('expected raw.txt OR reference-folder target-folder')
    except (OSError,ValueError,KeyError,TypeError,struct.error) as e:result=dict(status='blocked',reason=str(e))
    print(json.dumps(result,indent=2))
    sys.exit(dict(matched=0,divergent=1,blocked=2,unverified=3)[result['status']])
