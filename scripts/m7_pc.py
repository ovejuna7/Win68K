"""Optional QEMU PC hardware comparison. No Mac tests depend on it."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import time
import uuid

root=Path(__file__).resolve().parents[1]
folder=root/'out/m7'/('pc-'+uuid.uuid4().hex)
folder.mkdir()
print(folder,flush=True)
watcom=root/'local/tools/watcom/binnt64'
subprocess.run([watcom/'wasm.exe','-0','-q',root/'tests/fixtures/pcboot.asm'],cwd=folder,check=True)
subprocess.run([watcom/'wlink.exe','option','quiet','format','dos','com','file','pcboot.obj'],cwd=folder,check=True)
boot=(folder/'pcboot.com').read_bytes()
game=(root/'local/m7/CGTRIS.EXE').read_bytes()
assert len(boot)==512 and len(game)<=17*512
assert hashlib.sha256(game).hexdigest()=='619273ddc819ae36a7037e678e7443a6e039fef24898715fe46b2259ce86793f'
(folder/'pc.img').write_bytes((boot+game).ljust(1474560,b'\0'))
qemu=subprocess.Popen([sys.argv[1],'-nodefaults','-display','none','-nic','none','-vga','std',
    '-boot','a','-qmp','stdio','-drive','if=floppy,file=pc.img,format=raw,readonly=on'],
    stdin=subprocess.PIPE,stdout=subprocess.PIPE,cwd=folder,text=True)
def command(cmd,**args):
    qemu.stdin.write(json.dumps({'execute':cmd,'arguments':args})+'\n')
    qemu.stdin.flush()
    while True:
        response=json.loads(qemu.stdout.readline())
        if 'return' in response:
            return response['return']
        assert 'error' not in response,response
def frame(name):
    command('screendump',filename=name+'.ppm')
    command('pmemsave',val=0xb8000,size=16384,filename=name+'.bin')
    data=(folder/(name+'.bin')).read_bytes()
    border=[]
    for y in range(200):
        row=(y%2)*8192+(y//2)*80
        border.extend(data[row+30:row+32]+data[row+52:row+54])
    print(name,hashlib.sha256(data).hexdigest(),'border',hashlib.sha256(bytes(border)).hexdigest())
    return data
try:
    assert 'QMP' in json.loads(qemu.stdout.readline())
    command('qmp_capabilities')
    time.sleep(2)
    a=frame('initial')
    command('send-key',keys=[{'type':'qcode','data':'left'}])
    time.sleep(.2)
    b=frame('moved')
    command('send-key',keys=[{'type':'qcode','data':'esc'}])
    time.sleep(.25)
    command('send-key',keys=[{'type':'qcode','data':'spc'}])
    time.sleep(.25)
    c=frame('returned')
    assert a!=b and b!=c
finally:
    qemu.kill()
    qemu.wait()
