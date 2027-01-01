"""Build a raw floppy from two cross-compiled binaries and zero fill."""
import hashlib
from pathlib import Path
from struct import iter_unpack, pack

OUT = Path(__file__).resolve().parents[1] / 'out/se30'
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from se30_layout import L
SIZE = L.FLOPPY * L.SECTOR
TRANSFER = L.TRANSFER


def total(data):
    return sum(x for x, in iter_unpack('>I', data)) & 0xffffffff


def build(boot, kernel):
    if len(boot) != L.BOOT_BYTES or boot[:4] != b'LK\x60\x00':
        raise ValueError('Missing Macintosh boot blocks')
    if kernel[4:8] != b'W68K' or len(kernel) > TRANSFER - 4:
        raise ValueError('Invalid SE/30 kernel header or size')
    payload = kernel.ljust(TRANSFER - 4, b'\0')
    payload += pack('>I', -total(payload) & 0xffffffff)
    if total(payload):
        raise ValueError('Incorrect floppy payload checksum')
    return (boot + payload).ljust(SIZE, b'\0')


if __name__ == '__main__':
    kernel = (OUT / 'kernel.bin').read_bytes()
    image = build((OUT / 'boot.bin').read_bytes(), kernel)
    target = OUT / 'Win68K-SE30.dsk'
    target.write_bytes(image)
    if target.read_bytes() != image:
        raise IOError('Floppy readback failed')
    print(f'{target.name}, {len(image)} bytes, {len(kernel)} kernel bytes, '
          f'SHA256 {hashlib.sha256(image).hexdigest()}')
