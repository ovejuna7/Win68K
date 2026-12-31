"""Join private machine panel observations to host stops and the W1 inventory.

Reading a previous panel is optional. No owner input is needed by the build.
The resulting report belongs under out/retail31 alongside the private logs.
"""
import argparse
import csv
from collections import defaultdict
from hashlib import sha256
from pathlib import Path
import re
import struct
import tempfile
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from check_wine16 import ROOT, read_imports

def require(value,message):
    if not value:
        raise ValueError(message)

def rows(path):
    with path.open(encoding="utf-8-sig",newline="") as f:
        yield from csv.DictReader(f)

def indexed(records):
    result={}
    for row in records:
        k=row["ram"],row["name"]
        require(k not in result,("duplicate",k))
        result[k]=row
    return result

def panel(live):
    for folder in live:
        for path in sorted(folder.glob("panel*-*M/observations.csv")):
            require((path.parent/"m7.ok").is_file(),path)
            boot=(path.parent/"source.sha256").read_text().strip()
            for row in rows(path):
                require(row["boot_sha256"]==boot and path.parent.name.endswith("-"+row["ram"]),path)
                yield dict(row,log=path.parent.name,run=folder.name)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--host",required=True,type=Path)
    parser.add_argument("--inventory",required=True,type=Path)
    parser.add_argument("--previous",type=Path)
    parser.add_argument("live",nargs="+",type=Path)
    args=parser.parse_args()
    current=indexed(panel(args.live))
    prior=indexed(rows(args.previous)) if args.previous else {}
    owner=ROOT/"local/retail31"
    identities={r["name"]:r["sha256"] for r in rows(owner/"manifest.csv")}
    expected={(ram,name) for ram in ("4M","128M") for name in identities}
    require(len(identities)==28 and current.keys()==expected,"incomplete panel")
    require(not args.previous or prior.keys()==expected,"incomplete previous panel")
    require(len({r["boot_sha256"] for r in current.values()})==1,"mixed desktop builds")
    require(not prior or len({r["boot_sha256"] for r in prior.values()})==1,"mixed baseline")
    payloads={}
    for name,digest in identities.items():
        require(Path(name).name==name,name)
        payloads[name]=(owner/"panel"/name).read_bytes()
        require(sha256(payloads[name]).hexdigest()==digest,name)
    hosts={}
    for row in rows(args.host/"stops.csv"):
        key=row["kib"],row["name"]
        require(key not in hosts,("duplicate host",key))
        hosts[key]=row
    require(len(hosts)==len(expected),"incomplete host panel")
    # These are absolute KERNEL values, never callable imports.
    bound={"KERNEL.113","KERNEL.114","KERNEL.178"}
    bound.update(m+"."+str(o) for m,_,o,_ in read_imports())
    unresolved=defaultdict(dict)
    all_keys=set()
    for r in rows(args.inventory/"relocations.csv"):
        name=r["application"]+".EXE"
        require(name in identities,name)
        key=r["key"]
        all_keys.add(key)
        if key not in bound:
            offset=int(r["file_offset_hex"],16)
            binary=payloads[name]
            kind,flags,_,_,index=struct.unpack_from("<BBHHH",binary,offset)
            require(kind==int(r["type"]) and flags==int(r["flags"]),(name,offset))
            if flags&3==2:
                # A named fixup records the offset into the NE import-name
                # table. That number is not an export ordinal.
                ne=struct.unpack_from("<I",binary,60)[0]
                at=ne+struct.unpack_from("<H",binary,ne+42)[0]+index
                target=binary[at+1:at+1+binary[at]].decode("ascii").upper()
                require(target==r["target"],(name,offset,target))
            else:
                require(flags&3==1 and index==int(r["target"]),(name,offset))
            unresolved[name].setdefault(key,(offset,index,r["module"],r["target"]))
    require(len(all_keys)==644,"W1 snapshot drift")
    details={r["key"]:r for r in rows(args.inventory/"inventory.csv")}
    result=[]
    for k,r in sorted(current.items()):
        ram,name=k
        require(r["sha256"]==identities[name] and (not prior or prior[k]["sha256"]==r["sha256"]),k)
        h=hosts[str(int(r["capacity"])//1024),name]
        gaps=unresolved[name]
        first=next(iter(gaps),"")
        entered=r["mode"]=="8"
        require(entered==(int(r["steps"])>0)==(int(h["steps"])>0)==(not first),("entry",k))
        if first:
            match=re.fullmatch(r"NE IMPORT (\w+) ([0-9A-F]+) ([0-9A-F]+)",h["message"])
            offset,index,module,target=gaps[first]
            require(match and match[1]==module and int(match[3],16)==index and
                    int(match[2],16)==(offset&0xffff),("first stop",k,h["message"],first))
        result.append(dict(r,previous_mode=prior[k]["mode"] if prior else "",host_stop=h["stop"],
            first_import=first,requested=target if first else "",wine_name=details.get(first,{}).get("wine_name",""),
            gap_count=len(gaps),missing=" ".join(gaps)))
    dest=Path(tempfile.mkdtemp(prefix="comparison-",dir=ROOT/"out/retail31"))
    with (dest/"comparison.csv").open("x",newline="") as f:
        w=csv.DictWriter(f,fieldnames=result[0])
        w.writeheader()
        w.writerows(result)
    # Preserve the W1 ownership of the remaining gaps and recompute
    # reach from current bindings instead of copying old priorities.
    affected=defaultdict(list)
    for name,missing in unresolved.items():
        for key in missing:
            affected[key].append(name)
    work={row["key"]:row for row in rows(args.inventory/"gap-order.csv")}
    with (dest/"dependencies.csv").open("x",newline="") as f:
        w=csv.writer(f)
        w.writerow(["key","service","owner","affected","executables","first_for"])
        for key in sorted(affected,key=lambda k:(-len(affected[k]),k)):
            programs=sorted(affected[key])
            first=[name for name in programs if next(iter(unresolved[name]))==key]
            task=work.get(key,{})
            w.writerow([key,task.get("service",""),task.get("owner","unclassified"),
                        len(programs)," ".join(programs)," ".join(first)])
    print(dest)
    print(len(affected),"distinct direct gaps,",sum(map(len,affected.values())),"application/key pairs")
    for ram in ("4M","128M"):
        group=[r for r in result if r["ram"]==ram]
        print(ram,sum(r["mode"]=="8" for r in group),"entered",len(group),"records")
        if prior:
            print("entry changes",[(r["name"],r["previous_mode"],r["mode"]) for r in group
                  if r["mode"]!=r["previous_mode"]])

if __name__=="__main__":
    main()
