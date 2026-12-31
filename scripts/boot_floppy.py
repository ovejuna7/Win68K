"""Create a private disposable System 7.1 floppy for an SE/30 session."""
from pathlib import Path
import sys

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / 'local/tools/python'))
from machfs import Volume

def read_volume(data):
    volume = Volume()
    volume.read(data)
    return volume

def main():
    target = Path(sys.argv[1]).resolve()
    if target.parent.parent != root / 'out' or target.suffix != '.dsk':
        raise ValueError('Expected a new floppy in a session under out/')
    source = (root / 'local/disks/System71.dsk').read_bytes()
    if len(source) != 1474560 or source[:2] != b'LK' or source[1024:1026] != b'BD':
        raise ValueError('Expected a raw 1.44 MB bootable HFS floppy')
    system = read_volume(source)
    # machfs omits the volume name when reading an HFS master directory block.
    system.name = source[1061:1061 + source[1060]].decode('mac_roman')
    demo = read_volume((root / 'out/mac/Win68K.dsk').read_bytes())
    path = ('System Folder', 'Startup Items', 'Win68K')
    system[path] = demo['Win68K']
    image = system.write(size=len(source), desktopdb=True)
    if image[:2] != b'LK' or not int.from_bytes(image[1116:1120], 'big'):
        raise ValueError('Missing System boot blocks or System Folder ID')
    check = read_volume(image)
    for key in [('System Folder', 'System'), ('System Folder', 'Finder'), path]:
        for attr in ('type', 'creator', 'data', 'rsrc'):
            if getattr(check[key], attr) != getattr(system[key], attr):
                raise ValueError(f'Failed to verify {key} {attr}')
    with target.open('xb') as f:
        f.write(image)
    print(f'Created private System 7.1 startup floppy in {target.parent.name}')

if __name__ == '__main__':
    main()
