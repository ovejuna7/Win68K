"""Isolated allocation and executable-slot checks on disposable images."""
from pathlib import Path
import os
import shutil
import subprocess
import tempfile

root=Path(__file__).resolve().parents[1]
dest=Path(tempfile.mkdtemp(prefix="memory-",dir=root/"out"))
print(dest,flush=True)
with (dest/"build.log").open("w") as log:
    subprocess.run([root/"Win68K.cmd","build-se30","-Isolated"],cwd=root,stdout=log,
                   stderr=subprocess.STDOUT,env=dict(os.environ,WIN68K_MEMORY_TEST="1"),check=True)
trial=next(line[12:] for line in (dest/"build.log").read_text().splitlines() if line.startswith("Trial build "))
image=Path(trial)/"out/se30/Win68K-Desktop.dsk"
profiles=[("macse30",root/"local/roms",["4M","128M"])]
if "WIN68K_QUADRA_ROMS" in os.environ:
    profiles.append(("macqd700",Path(os.environ["WIN68K_QUADRA_ROMS"]).resolve(),["4M","68M"]))
else:
    print("SKIP Quadra ROMs absent")
for machine,roms,sizes in profiles:
    for ram in sizes:
        for attempt in range(3):
            path=dest/f"{machine}-{ram}-{attempt}"
            path.mkdir()
            shutil.copyfile(image,path/"boot.dsk")
            with (path/"mame.log").open("w") as log:
                result=subprocess.run([root/"local/tools/mame/mame.exe",machine,"-noreadconfig","-numprocessors","2",
                    "-skip_gameinfo","-ramsize",ram,"-rompath",roms,"-video","none","-sound","none","-nothrottle",
                    "-seconds_to_run","240","-autoboot_delay","1","-autoboot_script",root/"tests/memory.lua",
                    "-flop1","boot.dsk"],cwd=path,stdout=log,stderr=subprocess.STDOUT,timeout=180)
            if (result.returncode&0xffffffff) in (0xc0000005,0xc0000374) and attempt<2:
                print("MAME host crash",path,flush=True)
                continue
            result.check_returncode()
            assert image.read_bytes()==(path/"boot.dsk").read_bytes()
            values=list(map(int,(path/"probe.txt").read_text().split()))
            print(machine,ram,values,flush=True)
            assert values[0]==0 and values[8]==393216
            assert values[11]==4 and values[12]==(30 if machine=="macse30" else 40)
            assert values[3]==(393216 if ram=="4M" else 655360)
            break
