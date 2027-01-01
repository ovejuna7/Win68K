"""Local compatibility checks. Run after test-m89, with optional owner media."""
import argparse
import csv
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
import sys
sys.path.insert(0,str(ROOT/'scripts'))
from se30_layout import L,sparse_count,unpack
LOCAL = ROOT / "local/retail31"
OUT = ROOT / "out/retail31"
TEST = ROOT / "tests"
RUNNER = ROOT / "out/host/Release/trials.exe"
BOOT = ROOT / "out/se30/Win68K-Desktop.dsk"


def digest(raw):
    return hashlib.sha256(raw).hexdigest()


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def capture(folder, start, duration):
    import wave
    import array
    with wave.open(str(folder/"capture.wav")) as f:
        require(f.getframerate()==48000 and f.getsampwidth()==2, "Expected 48 kHz capture")
        f.setpos(round(48000*start))
        data=array.array("h",f.readframes(round(48000*duration)))
        return data[::f.getnchannels()]


def check_effects(folder, files):
    """Match the emulated ASC output against the untouched PCM, independent of guest position."""
    import io
    import math
    import wave
    seen=set()
    for row in (folder/"log.txt").read_text(errors="replace").splitlines():
        if not row.startswith("effect\t"):
            continue
        _,name,ts,_,size=row.split()
        name=name.upper()
        with wave.open(io.BytesIO(files[name])) as f:
            src=[x-128 for x in f.readframes(f.getnframes())]
        require(len(src)==int(size) and len(src)>100 and name not in seen, name)
        seen.add(name)
        a=capture(folder,float(ts)-.5,len(src)/22050+1)
        # Ignore the machine's initial positive DC offset. Find the strongest
        # excursion and refine alignment over +/-4 ms before scoring all frames.
        peak=max(range(len(src)),key=lambda i: abs(src[i]))
        start=round(peak*48000/22050)
        lag=max(range(12000+start,26400+start),
                key=lambda i:abs(a[i]) if abs(a[i])<16000 else 0)-start

        def corr(offset,stride):
            xy=xx=yy=0
            for i in range(50,len(src)-50,stride):
                x=src[i]
                y=a[offset+round(i*48000/22050)]
                xy+=x*y
                xx+=x*x
                yy+=y*y
            return xy/math.sqrt(max(1,xx*yy))

        offset=max(range(lag-192,lag+193),key=lambda i:corr(i,51))
        score=corr(offset,1)
        print(f"{name} {len(src)/22050:.4f}s correlation {score:.5f}",flush=True)
        require(score>.90 and max(map(abs,a[-4800:]))<100, name+" output mismatch or no silence")
    require(seen=={k for k in files if k.endswith(".WAV")}, "Incomplete effect capture")


def check_tone(folder, replay):
    """Find actual bipolar crossings, ignoring leading power-on DC."""
    tags={row.split()[0]:float(row.split()[1]) for row in
          (folder/"log.txt").read_text(errors="replace").splitlines()
          if row.startswith(("playing\t","replay\t"))}
    for tag in (("playing","replay") if replay else ("playing",)):
        a=capture(folder,tags[tag]-1.5,12.5)
        rises=[]
        low=False
        for i,v in enumerate(a):
            if v<-1000:
                low=True
            elif v>1000 and low:
                rises.append(i)
                low=False
        require(len(rises)>60, "No sustained signal")
        seconds=(rises[-1]-rises[0])/48000
        hz=(len(rises)-1)/seconds
        gap=max(x-y for x,y in zip(rises[1:],rises))
        print(f"{tag} {hz:.3f} Hz, {seconds:.4f}s, longest cycle {gap} frames", flush=True)
        require(abs(hz-441)<1 and gap<480, "Unexpected frequency or gap")
        if tag=="replay":
            require(abs(seconds-9.5)<.12,"Incomplete tone")
        else:
            require(seconds<9.35,"Did not interrupt tone")
        start=rises[-1]+2400
        require(len(a)>start+19200 and max(map(abs,a[start:start+19200]))<100, "Dirty silence")


def wave_fixture():
    """Ten seconds of unsigned mono PCM with a silent half-second tail."""
    import math
    rate = 3200
    data = bytes(128+round(80*math.sin(2*math.pi*441*i/rate)) if i < 19*rate//2 else 128
                 for i in range(10*rate))
    return struct.pack("<4sI8sIHHIIHH4sI", b"RIFF",36+len(data),b"WAVEfmt ",16,1,1,
                       rate,rate,1,8,b"data",len(data))+data


def media(files):
    image = bytearray(1474560)
    image[:512] = (ROOT / "out/m7/M7.dsk").read_bytes()[:512]
    image[512:515] = b"\xf0\xff\xff"
    cluster = 2
    for i, (name, raw) in enumerate(files.items()):
        stem, ext = name.split(".")
        key = (stem.ljust(8) + ext.ljust(3)).encode("ascii")
        count = (len(raw) + 511) // 512
        require(len(key) == 11 and i < 224 and 0 < count <= 2849-cluster, name)
        struct.pack_into("<11sB14xHI", image, 9728+i*32, key, 32, cluster, len(raw))
        offset = (31+cluster)*512
        image[offset:offset+len(raw)] = raw
        for j in range(count):
            pos = 512+cluster*3//2
            value = 4095 if j+1 == count else cluster+1
            prior = struct.unpack_from("<H", image, pos)[0]
            word = (prior & 15) | (value << 4) if cluster & 1 else (prior & 61440) | value
            struct.pack_into("<H", image, pos, word)
            cluster += 1
        require(image[offset:offset+len(raw)] == raw, name)
    image[5120:9728] = image[512:5120]
    return image


def machine(folder, ram, files, script, boot=None, quadra=None):
    # Some Windows MAME builds crash in device teardown or floppy I/O.
    # Never reuse an exchange disk, accept a crashed run or retry a guest failure.
    for attempt in range(3):
        try:
            return machine_attempt(folder, ram, files, script, boot, quadra)
        except subprocess.CalledProcessError as exc:
            log = (folder/"log.txt").read_text(errors="replace")
            if (attempt == 2 or (exc.returncode & 0xffffffff) not in (0xc0000005,0xc0000374)
                    or "FAIL" in log):
                raise
            evidence = folder.with_name(folder.name+f"-mame-crash-{attempt+1}")
            folder.rename(evidence)
            print(f"MAME host exit 0x{exc.returncode&0xffffffff:08x}. Preserved",evidence,"and retrying on fresh media",flush=True)


def machine_attempt(folder, ram, files, script, boot=None, quadra=None):
    folder.mkdir()
    print(folder, flush=True)
    disk = media({"CLICK.EXE": (ROOT / "out/win16/click.exe").read_bytes(), **files})
    if boot is None:
        boot = BOOT.read_bytes()
    for name, data in [("boot.dsk", boot), ("M7.dsk", disk)]:
        (folder/name).write_bytes(data)
        (folder/name).chmod(0o444)
    (folder/"source.sha256").write_text(digest(boot)+"\n")
    (folder/"phase.txt").write_text("m7\n")
    (folder/"m7.lua").write_text(script)
    cmd = [ROOT/"local/tools/mame/mame.exe", "macse30", "-noreadconfig", "-skip_gameinfo",
           "-ramsize", ram, "-rompath", ROOT/"local/roms", "-mouse", "-video", "none",
           "-sound", "none", "-nothrottle", "-numprocessors", "2", "-seconds_to_run", "1400",
           "-autoboot_delay", "1", "-autoboot_script", TEST/"m4.lua", "-snapview", "native",
           "-flop1", "boot.dsk"]
    if quadra:
        cmd[1]="macqd700"
        cmd[cmd.index("-rompath")+1]=quadra
    if any(k.endswith(".WAV") for k in files):
        cmd.extend(["-wavwrite","capture.wav"])
    with (folder/"log.txt").open("w") as log:
        run = subprocess.run(cmd, cwd=folder, timeout=1400, stdout=log, stderr=subprocess.STDOUT)
    print((folder/"log.txt").read_text(errors="replace")[-950:], flush=True)
    run.check_returncode()
    require((folder/"m7.ok").is_file(), folder)
    require((folder/"M7.dsk").read_bytes() == disk and (folder/"boot.dsk").read_bytes() == boot, "Media changed")



def symbol_address(symbol):
    import re
    tool = ROOT/"local/tools/gcc/m68k-elf/bin/m68k-elf-nm.exe"
    symbols = subprocess.check_output([tool, BOOT.with_name("kernel.elf")], text=True)
    rows = re.findall(r"^([a-fA-F0-9]+) [bB] "+symbol+r"$", symbols, re.M)
    require(len(rows) == 1, symbol)
    return int(rows[0], 16)


def exchange_snapshot():
    """Read only the guest's RAM exchange sectors, using this build's symbols."""
    address=symbol_address
    return """
    local seen={}
    local f=assert(io.open("exchange.dsk","wb"))
    for lba=%d,%d do
        local slot=mem:read_u16(%d+2*lba)
        assert(slot<=%d and not seen[slot],"invalid RAM exchange mapping")
        if slot~=0 then seen[slot]=true end
        if slot==0 then f:write(string.rep(string.char(0),512))
        else
            local base=%d+(slot-1)*512
            for i=0,511,4 do f:write(string.pack(">I4",mem:read_u32(base+i))) end
        end
    end
    f:close()
    local used=0
    for lba=0,%d do
        if mem:read_u16(%d+2*lba)~=0 then used=used+1 end
    end
    print("RAM disk slots occupied / free",used,%d-used)
    """ % (L.EXCHANGE,L.SECTORS-1,address("index_map"),L.SLOTS,address("blocks"),
           L.SECTORS-1,address("index_map"),L.SLOTS)


def bitmap_check(path):
    raw = path.read_bytes()
    require(len(raw) == 1474560 and raw[512:5120] == raw[5120:9728], "FAT mirrors")
    entries = [i for i in range(9728,16896,32) if raw[i:i+11] == b"X       BMP"]
    require(len(entries) == 1, "X.BMP missing or duplicate")
    cluster, size = struct.unpack_from("<HI", raw, entries[0]+26)
    seen, blocks = set(), bytearray()
    while len(blocks) < size:
        require(2 <= cluster <= 2848 and cluster not in seen, "bad FAT chain")
        seen.add(cluster)
        start = (31+cluster)*512
        blocks += raw[start:start+512]
        pair = struct.unpack_from("<H", raw, 512+3*cluster//2)[0]
        cluster = (pair >> (4*(cluster&1))) & 4095
    require(cluster >= 4088 and size >= 62, "chain length")
    header = struct.unpack_from("<2sIII", blocks)
    require(header == (b"BM",size,0,62), "file header")
    dib = struct.unpack_from("<IiiHHII", blocks, 14)
    require(dib[:6] == (40,512,324,1,1,0), "BITMAPINFOHEADER")
    require(blocks[54:62] == bytes.fromhex("00000000ffffff00"), "monochrome palette")
    width, height = dib[1:3]
    stride = (width+31)//32*4
    require(size == 62+height*stride and dib[6] in (0,height*stride), "DIB row alignment")
    ink = {(x,y) for y in range(height) for x in range(width)
           if not blocks[62+(height-1-y)*stride+x//8] & (128 >> (x&7))}
    # Straight line on pixel centers with excluded endpoint and ties rounded up.
    expected = {(66+i,51+(27*i+30)//60) for i in range(60)}
    require(ink == expected, f"{len(ink)} pixels, mismatch {sorted(ink ^ expected)[:8]}")
    print("PASS X.BMP FAT12, header, palette, bottom-up 64-byte rows and all pixels")


def cold_boot(path):
    """Carry only the saved exchange partition across a fresh emulator process."""
    raw = path.read_bytes()
    require(len(raw)==1474560 and raw[512:5120]==raw[5120:9728], "FAT mirrors")
    names = [i for i in range(9728,16896,32) if raw[i:i+11]==b"EDITED  TXT"]
    require(len(names)==1, "EDITED.TXT missing or duplicate")
    cluster, size = struct.unpack_from("<HI",raw,names[0]+26)
    require(2<=cluster<=2848 and size==13, "directory entry")
    link = struct.unpack_from("<H",raw,512+3*cluster//2)[0] >> (4*(cluster&1))
    start = (31+cluster)*512
    require(link&4095>=4088 and raw[start:start+size]==b"abcone\r\ntwo\r\n", "saved file")
    print("PASS independently decoded FAT12 entry, mirrors and CRLF bytes")
    return exchange_boot(raw)


def exchange_boot(raw):
    image = bytearray(BOOT.read_bytes())
    require(len(raw)==L.FLOPPY*512,'exchange length')
    unpack(image)
    offset = L.MAP*512
    magic,count,_ = struct.unpack_from(">4sII",image,offset)
    require(magic==b"W6R1" and count<=L.SLOTS, "boot format")
    sectors = {}
    for i,number in enumerate(struct.unpack_from(f">{count}H",image,offset+12)):
        if number<L.EXCHANGE:
            sectors[number] = image[(L.BODY+i)*512:(L.BODY+1+i)*512]
    for i in range(2880):
        data = raw[i*512:(i+1)*512]
        if any(data):
            sectors[L.EXCHANGE+i] = data
    sparse_count(len(sectors),reserve=False)
    body = b"".join(sectors.values())
    check = 0
    for byte in body:
        check = (check*33+byte)&0xffffffff
    image[offset:L.BODY*512] = bytes((L.BODY-L.MAP)*512)
    struct.pack_into(f">4sII{len(sectors)}H",image,offset,b"W6R1",len(sectors),check,*sectors)
    image[L.BODY*512:L.BODY*512+len(body)] = body
    return image


def full_volume():
    # A single file consumes all clusters. Sparse RAM media omit its zero data.
    raw = media({"FILL.BIN": bytes(2847*512)})
    raw[3:11] = b"WIN68K  "
    raw[39:43] = struct.pack("<HH",2880,0x574b)
    return raw


def panel_report(folder, group, ram, inventory):
    """Record only fields valid after entry, and catch regressions before teardown."""
    required={"CLOCK.EXE","WINVER.EXE","NOTEPAD.EXE","WINMINE.EXE","SOL.EXE",
              "CALC.EXE","SOUNDREC.EXE","MPLAYER.EXE","CHARMAP.EXE","CALENDAR.EXE",
              "CLIPBRD.EXE","SYSEDIT.EXE","PIFEDIT.EXE","TASKMAN.EXE","REGEDIT.EXE","WINTUTOR.EXE","CONTROL.EXE"}
    found={}
    released={}
    for row in (folder/"log.txt").read_text(errors="replace").splitlines():
        fields=row.split("\t")
        if fields[0] not in ("panel","released"):
            continue
        name=fields[1].upper()
        target=found if fields[0]=="panel" else released
        require(name in group and name not in target, row)
        target[name]=fields[2:]
    require(found.keys()==released.keys()==group.keys(), "Incomplete machine panel")
    build=(folder/"source.sha256").read_text().strip()
    with (folder/"observations.csv").open("w",newline="") as out:
        w=csv.writer(out)
        w.writerow(["boot_sha256","ram","name","version","sha256","seconds_to_observation",
                    "mode","stop","code","detail","steps","csip","calls","paints","arena",
                    "last_api","idle","capacity","released","stack","footprint"])
        for name,values in found.items():
            require(len(values)==13 and len(released[name])==3,name)
            entered=values[1]=="8"
            if not entered:
                values[9]=values[10]=""
            w.writerow([build,ram,name,inventory[name]["file_version"],digest(group[name]),
                        *values,*released[name]])
            require(entered or name not in required, name+" no longer enters application code")
            require(int(values[12])==(384 if ram=="4M" else 640)*1024, name+" capacity")
            require((values[2],released[name][0])==(("0","7") if entered else ("8","8")),name+" stop")
            require((int(values[5])>0)==entered and int(released[name][1])<0x20000,name+" execution")
    print("PASS raw panel",ram,len(found),"entered",sum(v[1]=="8" for v in found.values()),flush=True)


def main():
    global BOOT
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--shared", action="store_true", help="Test the Quadra with only project fixtures")
    parser.add_argument("--boot", type=Path, help="Desktop image in an isolated build, alongside matching kernel.elf")
    parser.add_argument("--quadra-roms", type=Path, help="Local MAME ROM directory for the Quadra 700 test")
    parser.add_argument("--ram", choices=["4M", "68M", "128M"], action="append")
    parser.add_argument("--recorder-dll",type=Path,help="Owner-supplied companion for the separate Recorder case")
    parser.add_argument("--case", choices=["clock", "desktop", "notepad", "errors", "winmine", "sol", "calc", "pbrush", "soundrec", "effects", "handover", "mplayer", "panel", "tasks", "charmap", "calendar", "utilities", "pifedit", "documents", "recorder"], action="append")
    parser.add_argument("--group",type=int,choices=range(4),action="append",help="Panel disk number")
    args = parser.parse_args()
    if args.boot:
        BOOT=args.boot.resolve()
    if args.ram and ("68M" if not args.quadra_roms else "128M") in args.ram:
        parser.error("Use 4M or 68M for Quadra, 4M or 128M for SE/30")
    if args.shared and not args.quadra_roms:
        parser.error("--shared requires --quadra-roms")
    if args.quadra_roms and (args.case or args.group):
        parser.error("SE/30 cases and groups cannot be combined with --quadra-roms")
    files={}
    inventory={}
    if not args.shared:
        if not (LOCAL/"manifest.csv").is_file():
            print("SKIP local retail inputs unavailable")
            return
        with (LOCAL/"manifest.csv").open() as source:
            for row in csv.DictReader(source):
                name = row["name"]
                require(Path(name).name == name and name.endswith(".EXE"), name)
                raw = (LOCAL/"panel"/name).read_bytes()
                require(digest(raw) == row["sha256"] and len(raw) == int(row["size"]), name)
                files[name] = raw
                inventory[name]=row
        require(len(files) == 28, "Incomplete local panel")
    OUT.mkdir(exist_ok=True, parents=True)
    dest = Path(tempfile.mkdtemp(dir=OUT, prefix="live-"))
    for ram in args.ram or (["4M","68M"] if args.quadra_roms else ["4M","128M"]):
        if args.quadra_roms:
            script=(TEST/"quadra.lua").read_text()
            guest=(ROOT/"out/m7/CGTRIS.EXE").read_bytes()
            require(digest(guest)=="619273ddc819ae36a7037e678e7443a6e039fef24898715fe46b2259ce86793f", "CGTRIS.EXE")
            group={"CGTRIS.EXE":guest}
            if not args.shared:
                group["CLOCK.EXE"]=files["CLOCK.EXE"]
                script=script.replace("local retail=false","local retail=true")
            machine(dest/("quadra-"+ram),ram,group,script,quadra=args.quadra_roms.resolve())
            continue
        for case in args.case or ["clock","desktop","notepad","errors","winmine","sol","calc",
                                  "pbrush","mplayer","soundrec","effects","handover","tasks","charmap","calendar","panel"]:
            if case=="panel":
                # Balance initial loading cost across disposable boots.
                ranked=sorted(files,key=lambda name:len(files[name]),reverse=True)
                body=(TEST/"retail_panel.lua").read_text()
                common=(TEST/"retail_common.lua").read_text()
                for index in args.group or range(4):
                    group={name:files[name] for name in ranked[index::4]}
                    names=",".join('"'+name.lower()+'"' for name in group)
                    script=common.replace("-- TEST",body.replace("-- NAMES",names)).replace("-- OPTIONS","abort")
                    folder=dest/(f"panel{index}-"+ram)
                    machine(folder,ram,group,script)
                    panel_report(folder,group,ram,inventory)
                continue
            if case=="handover":
                sequence=[]
                for app in ("mplayer","effects"):
                    body=(TEST/f"retail_{app}.lua").read_text()
                    sequence.append("    do local test=(function()\n"+body+"\n    end)() test(...) end")
                script="return function(...)\n"+"\n".join(sequence)+"\nend"
            else:
                script = (TEST/f"retail_{case}.lua").read_text()
            if case=="tasks":
                prefix=(TEST/"retail_desktop.lua").read_text().split("-- TWO RETAIL")[0]
                script=prefix+script.replace("CLIPBOARD_ADDRESS",str(symbol_address("clipboard")))
                group={key:files[key] for key in ("CLOCK.EXE","NOTEPAD.EXE")}
            elif case == "desktop":
                group = {key: files[key] for key in ("CLOCK.EXE", "WINVER.EXE")}
            else:
                options = "305" if case == "clock" else "travel,button"
                script = (TEST/"retail_common.lua").read_text().replace("-- TEST", script).replace("-- OPTIONS", options)
                if case == "pbrush":
                    path=LOCAL/"panel/PBRUSH.DLL"
                    if not path.exists():
                        print("SKIP PBRUSH.DLL unavailable")
                        continue
                    sidecar=path.read_bytes()
                    with (LOCAL/"support.csv").open() as source:
                        hashes={row["sha256"] for row in csv.DictReader(source)
                                if row["source"].upper().endswith("/PBRUSH.DLL")}
                    require(hashes=={digest(sidecar)}, "PBRUSH.DLL")
                    group={"PBRUSH.EXE":files["PBRUSH.EXE"],"PBRUSH.DLL":sidecar}
                elif case in ("effects","handover"):
                    import wave
                    source=LOCAL/"sounds"
                    if not (source/"manifest.csv").is_file():
                        print("SKIP owner WAV inputs unavailable")
                        continue
                    group={"SOUNDREC.EXE":files["SOUNDREC.EXE"]}
                    effects=[]
                    with (source/"manifest.csv").open() as f:
                        for row in csv.DictReader(f):
                            name=row["name"]
                            require(name[:-4].isalnum() and name.endswith(".WAV") and name.isascii()
                                    and len(name)<=12 and name not in group, name)
                            raw=(source/name).read_bytes()
                            require(digest(raw)==row["sha256"] and len(raw)==int(row["size"]), name)
                            with wave.open(str(source/name)) as w:
                                require(w.getparams()[:3]==(1,1,22050), name)
                                effects.append('{"%s",%d}'%(name.lower(),w.getnframes()))
                            group[name]=raw
                    require(effects,"Empty WAV manifest")
                    if case=="handover":
                        require("TONE.WAV" not in group,"Reserved fixture name")
                        group.update({"MPLAYER.EXE":files["MPLAYER.EXE"],"TONE.WAV":wave_fixture()})
                    script=script.replace("-- EFFECTS",",".join(effects))
                elif case in ("soundrec","mplayer"):
                    name=case.upper()+".EXE"
                    group = {name: files[name], "TONE.WAV": wave_fixture(),
                             "BAD.WAV": wave_fixture()[:36]}
                elif case=="recorder":
                    path=args.recorder_dll or LOCAL/"panel/RECORDER.DLL"
                    require(path.is_file() and path.name.upper()=="RECORDER.DLL","Supply the original RECORDER.DLL")
                    dll=path.read_bytes()
                    require(dll[:2]==b"MZ" and len(dll)<1474560,"Invalid DLL")
                    print("Recorder companion SHA256",digest(dll),flush=True)
                    group={"RECORDER.EXE":files["RECORDER.EXE"],"RECORDER.DLL":dll}
                elif case=="documents":
                    group={k:files[k] for k in ("SYSEDIT.EXE","CLIPBRD.EXE")}
                elif case=="utilities":
                    group={k:files[k] for k in ("TASKMAN.EXE","REGEDIT.EXE")}
                elif case in ("charmap","calendar","pifedit"):
                    name=case.upper()+".EXE"
                    group={name:files[name]}
                    if case=="charmap":
                        script=script.replace("CLIPBOARD_ADDRESS",str(symbol_address("clipboard")))
                elif case == "calc":
                    group = {"CALC.EXE": files["CALC.EXE"]}
                elif case == "sol":
                    group = {"SOL.EXE": files["SOL.EXE"]}
                elif case == "winmine":
                    group = {"WINMINE.EXE": files["WINMINE.EXE"]}
                elif case == "clock":
                    group = {"CLOCK.EXE": files["CLOCK.EXE"]}
                else:
                    group = {"NOTEPAD.EXE": files["NOTEPAD.EXE"], "FOREIGN.EXE": files["NOTEPAD.EXE"],
                             "KNOWN.TXT": b"one\r\ntwo\r\n"}
            folder = dest/(case+"-"+ram)
            if case in ("notepad","pbrush"):
                script = script.replace("-- SNAPSHOT",exchange_snapshot())
            if case=="errors":
                group["LONG.TXT"] = b"line1\r\n"*36
                raw = full_volume()
                machine(folder, ram, group, script.replace("-- SNAPSHOT",exchange_snapshot()),exchange_boot(raw))
                require((folder/"exchange.dsk").read_bytes()==raw,"Volume changed on failure")
                continue
            machine(folder, ram, group, script)
            if case in ("soundrec","mplayer"):
                check_tone(folder,case=="soundrec")
            if case=="handover":
                check_tone(folder,False)
                check_effects(folder,{k:v for k,v in group.items() if k!="TONE.WAV"})
            if case=="effects":
                check_effects(folder,group)
            if case=="pbrush":
                bitmap_check(folder/"exchange.dsk")
            if case=="notepad":
                boot = cold_boot(folder/"exchange.dsk")
                cold = (TEST/"retail_cold.lua").read_text()
                script = (TEST/"retail_common.lua").read_text().replace("-- TEST",cold).replace("-- OPTIONS","nil")
                machine(dest/("cold-"+ram), ram, group, script, boot)


if __name__ == "__main__":
    main()
