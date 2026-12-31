"""Execute a bare 68030 ELF on QEMU virt and compare guest RAM to CTest output."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import time
from threading import Timer

folder = Path(__file__).resolve().parents[1] / 'out/cpu'
native='--native' in sys.argv
qemu = [sys.argv[1], '-M', 'virt', '-cpu', 'm68030', '-m', '8M',
        '-nodefaults', '-display', 'none', '-serial', 'none', '-qmp', 'stdio',
        '-device', 'loader,file='+('native.elf' if native else 'probe.elf')+',cpu-num=0']
if native:
    qemu+=['-device','loader,file=../m7/M7.dsk,addr=0x500000,force-raw=on']

def response():
    while True:
        line = proc.stdout.readline()
        if not line:
            raise RuntimeError('QEMU disconnected or timed out')
        msg = json.loads(line)
        if 'error' in msg:
            raise RuntimeError(msg['error'])
        if 'event' not in msg:
            return msg

def command(name, **args):
    req = dict(execute=name, arguments=args)
    proc.stdin.write(json.dumps(req).encode('ascii') + b'\n')
    proc.stdin.flush()
    return response()['return']

with subprocess.Popen(qemu, cwd=folder, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                      creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0)) as proc:
    timer = Timer(15, proc.kill)
    timer.start()
    try:
        print('QEMU', response()['QMP']['version'])
        command('qmp_capabilities')
        for _ in range(200):
            value = command('human-monitor-command', **{'command-line':'xp /1wx 0x106000'})
            if value.strip().endswith('0x00000003'):
                break
            if native and not value.strip().endswith('0x00000000'):
                print(command('human-monitor-command', **{'command-line':'xp /9wx 0x106000'}))
                raise RuntimeError('Native test failed at tests/native.c line '+str(int(value.split()[-1],16)))
            time.sleep(.05)
        else:
            raise RuntimeError(f'Expected guest counter 3, got {value!r}')
        if native:
            print(command('human-monitor-command', **{'command-line':'xp /9wx 0x106000'}))
        else:
            command('pmemsave', val=0x100000, size=21888, filename='result.raw')
        command('quit')
        if proc.wait(timeout=4) != 0:
            raise RuntimeError('QEMU exited abnormally')
    finally:
        timer.cancel()
        if proc.poll() is None:
            proc.kill()

if native:
    print('PASS native 68030 vs interpreter, 750000 game steps, REP and live code mutation')
    sys.exit()
actual = (folder / 'result.raw').read_bytes()
expected = (folder.parent / 'host/counter.raw').read_bytes()
if len(actual) != 21888 or actual != expected:
    raise RuntimeError('Guest frame differs from reference')
print('PASS 68030 virt, counter 3, 21888 bytes equal, SHA256', hashlib.sha256(actual).hexdigest())
