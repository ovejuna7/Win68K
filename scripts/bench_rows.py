"""Build serialized test images, run matched disposable SE/30 pairs."""
import argparse, hashlib, os, shutil, statistics, subprocess, tempfile
from pathlib import Path

root = Path(__file__).resolve().parents[1]
disk = 'Win68K-Desktop.dsk'
variants = ['scalar','c','asm']


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def build(folder, variant, glyph, bits, ddb=False, lookup=False):
    path = folder/variant
    path.mkdir()
    env = dict(os.environ, WIN68K_ROW='asm' if glyph or bits else variant, WIN68K_ROW_BENCH='1',
               WIN68K_GLYPH=variant if glyph else '', WIN68K_GLYPH_BENCH=str(int(glyph)),
               WIN68K_BITS=variant if bits else ('' if glyph else 'scalar'), WIN68K_BITS_BENCH=str(int(bits)))
    env["WIN68K_LOOKUP_BENCH"]=str(int(lookup))
    env["WIN68K_DDB_BENCH"]=str(int(ddb))
    with (path/'build.log').open('w') as log:
        subprocess.run([root/'Win68K.cmd','build-se30','-Isolated'], cwd=root, env=env, stdout=log,
                       stderr=subprocess.STDOUT, check=True)
    lines=(path/'build.log').read_text(errors='replace').splitlines()
    source=Path(next(line.removeprefix('Trial build ') for line in lines if line.startswith('Trial build ')))/'out/se30'
    for name in (disk,'kernel.map','kernel.asm','kernel.elf','desktop.bin'):
        shutil.copyfile(source/name,path/name)
    print(variant,digest(path/disk),(path/'desktop.bin').stat().st_size,flush=True)


def run(folder, variant, ram, glyph, bits, ddb=False, lookup=False):
    for attempt in range(3):
        try:
            return sample(folder,variant,ram,glyph,bits,ddb,lookup)
        except subprocess.CalledProcessError as exc:
            if (exc.returncode & 0xffffffff) not in (0xc0000005,0xc0000374) or attempt==2:
                raise
            print(f"Host crash 0x{exc.returncode&0xffffffff:08x}, retaining attempt and rerunning in a fresh directory",flush=True)


def sample(folder, variant, ram, glyph, bits, ddb, lookup):
    path = Path(tempfile.mkdtemp(dir=folder,prefix=variant+'-'+ram+'-'))
    image = folder/variant/disk
    shutil.copyfile(image,path/disk)
    (path/disk).chmod(0o444)
    with (path/'mame.log').open('w') as log:
        subprocess.run([root/'local/tools/mame/mame.exe','macse30','-noreadconfig','-numprocessors','2',
                        '-skip_gameinfo','-ramsize',ram,'-rompath',root/'local/roms',
                        '-video','none','-sound','none','-nothrottle','-seconds_to_run','180',
                        '-autoboot_delay','1','-autoboot_script',root/'tests/row_bench.lua',
                        '-flop1',disk],cwd=path,stdout=log,stderr=subprocess.STDOUT,check=True,timeout=150)
    if digest(image)!=digest(path/disk):
        raise ValueError('changed media')
    mode,hits,fallback,loops,copy,paint,frame,total,other=map(int,(path/'ticks.txt').read_text().split())
    packed=int(mode!=0)
    if lookup:
        if (mode!=variants.index(variant) or hits<256 or (fallback,loops,total,other)!=(256,4,hits*4,0)
                or not min(copy,paint)):
            raise ValueError(f'lookup result mismatch {path}')
    elif ddb:
        last=10239
        tail=255-(((last*37+19)^(last>>3))&255)
        if (mode,hits,fallback,loops,total,other)!=(variants.index(variant),260,10240,128,236,tail) or not min(copy,paint):
            raise ValueError(f'DDB guard or transfer mismatch {path}')
    elif bits:
        if (mode!=variants.index(variant) or (hits,fallback)!=(packed,1-packed) or
                total!=packed*(loops+9) or other!=(1-packed)*(loops+9) or not min(copy,paint)):
            raise ValueError(f'bit counters {path} {hits} {fallback}')
    elif glyph:
        if mode!=variants.index(variant) or (hits,fallback)!=((46,10) if packed else (0,56)) or not min(copy,paint) or (packed and total<=hits) or (not packed and (total or other<=fallback)):
            raise ValueError(f'glyph counters {path} {hits} {fallback}')
    elif (mode!=variants.index(variant) or (hits,fallback)!=(packed,2-packed) or
            total!=hits+packed*(loops+8) or other!=fallback+(1-packed)*(loops+8) or not min(copy,paint)):
        raise ValueError(f'dispatch or timing mismatch {path}')
    print(path.name,copy,loops,paint,frame,flush=True)
    return copy/loops,paint,frame


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    kind=parser.add_mutually_exclusive_group()
    kind.add_argument('--glyph',action='store_true')
    kind.add_argument('--bits',action='store_true')
    kind.add_argument('--ddb',action='store_true')
    kind.add_argument('--lookup',action='store_true')
    parser.add_argument('--build-only',action='store_true')
    parser.add_argument('--reuse',type=Path,help='existing matched image directory')
    parser.add_argument('--pairs',type=int,default=5)
    parser.add_argument('--ram',choices=['4M','128M'])
    args=parser.parse_args()
    if args.pairs<1:
        parser.error('positive pair count required')
    folder=args.reuse or Path(tempfile.mkdtemp(dir=root/'out',prefix='lookup-' if args.lookup else 'ddb-' if args.ddb else 'glyph-' if args.glyph else 'bits-' if args.bits else 'rows-'))
    print(folder,flush=True)
    if not args.reuse:
        for variant in variants:
            build(folder,variant,args.glyph,args.bits,args.ddb,args.lookup)
    if args.build_only:return
    for ram in ([args.ram] if args.ram else ('4M','128M')):
        base=run(folder,'scalar',ram,args.glyph,args.bits,args.ddb,args.lookup)
        samples={'c':[],'asm':[]}
        for i in range(args.pairs):
            for variant in (('asm','c') if i%2 else ('c','asm')):
                result=run(folder,variant,ram,args.glyph,args.bits,args.ddb,args.lookup)
                if result[2]!=base[2]:
                    raise ValueError('frame mismatch')
                samples[variant].append(result)
        for index,title in enumerate(('ordinal sweep ticks','256 mixed pairs ticks') if args.lookup else ('line ticks each' if args.glyph else 'copy ticks each','8 repaint ticks')):
            values=[[r[index] for r in samples[v]] for v in ('c','asm')]
            savings=[100*(a-b)/a for a,b in zip(*values)]
            print(ram,title,'scalar',base[index], 'C, ASM, paired % (min,median,max)',
                  [(min(v),statistics.median(v),max(v)) for v in [*values,savings]],flush=True)


if __name__=='__main__':
    main()
