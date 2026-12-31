"""Trace gate checks only for synchronous calls with a directly observable return."""
from collections import Counter
from pathlib import Path
import re,sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from build import root
from compare import require
# Per iteration. KERNEL telemetry once at end. Ordinals checked against local Wine.
GDI={22:4,34:12,45:48,48:24,52:24,68:24,69:24,74:12}
def contracts():
    result={}
    for p in (root/'third_party/wine-10.0').rglob('*.spec'):
        wanted=GDI if p.name=='gdi.exe16.spec' else {81:1,83:1,86:1} if p.name=='krnl386.exe16.spec' else {}
        for line in p.read_text().splitlines():
            hit=re.match(r'^\s*(\d+)\s+pascal\s+(-ret16\s+)?(\w+)\(([^)]*)\)',line)
            if not hit or int(hit[1]) not in wanted: continue
            widths={'word':1,'s_word':1,'ptr':2,'segptr':2,'str':2,'long':2}
            result[hit[3].upper()]=(sum(widths[t] for t in hit[4].split()),wanted[int(hit[1])])
    require(len(result)==11,'unexpected Wine signatures')
    return result
def check(lines):
    rules=contracts();counts=Counter()
    for line in lines:
        if ' => ' not in line:continue
        before,after=line.split(' => ')
        sp,name,*a=before.split()
        if name not in rules:continue
        width=rules[name][0]
        require(len(a)==width and (int(after.split()[-1],16)-int(sp,16))%65536==4+width*2,'gate cleanup '+name)
        if name=='BITBLT':
            words=[int(h,16) for h in a]
            dx=(16,13,16)[counts[name]%3]
            require(words[:4]==[0x20,0xcc,2,8] and words[5:9]==[8,32,4,dx] and words[4]!=words[9],'BitBlt stack order')
        counts[name]+=1
    require(dict(counts)=={k:v[1] for k,v in rules.items()},'missing gate '+str(counts))
    return counts
if __name__=='__main__':
    for p in sys.argv[1:]:print(check(Path(p).read_text().splitlines()))
