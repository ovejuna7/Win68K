"""Import the original v4.0 subtree from Microsoft's GitHub tarball."""
import hashlib
import os
from pathlib import Path
import sys
import tarfile
from tempfile import TemporaryDirectory

COMMIT = '2d04cacc5322951f187bb17e017c12920ac8ebe2'
TREE = 'c76f5199c39b0bcd5ec848afc249a188a2ac7e1c'
ROOT = Path(__file__).resolve().parents[1] / 'local/reference'
DEST = ROOT / 'msdos-4.0'


def git_id(kind, data):
    header = f'{kind} {len(data)}\0'.encode()
    return hashlib.sha1(header + data).digest()


def tree_id(files):
    entries = {}
    for path, value in files.items():
        first, slash, rest = path.partition('/')
        if slash:
            entries.setdefault(first + '/', {})[rest] = value
        else:
            entries[first] = value
    data = bytearray()
    for key in sorted(entries):
        item = entries[key]
        mode, digest = ('40000', tree_id(item)) if key.endswith('/') else item
        data.extend(f"{mode} {key.rstrip('/')}\0".encode() + digest)
    return git_id('tree', data)


def extract(archive):
    ROOT.mkdir(exist_ok=True, parents=True)
    if DEST.exists():
        raise FileExistsError(DEST)
    with TemporaryDirectory(dir=ROOT) as tmp, tarfile.open(archive, 'r:gz') as source:
        files = {}
        for member in source:
            parts = member.name.split('/')
            if len(parts) < 3 or parts[1] != 'v4.0' or member.isdir():
                continue
            name = '/'.join(parts[2:])
            if (not member.isfile() or any(p in ('', '.', '..') for p in parts)
                    or ':' in name or '\\' in name or member.size > 1_000_000
                    or len(files) >= 1281):
                raise ValueError(name)
            data = source.extractfile(member).read()
            path = Path(tmp) / name
            path.parent.mkdir(parents=True, exist_ok=True)
            with path.open('xb') as output:
                output.write(data)
            mode = '100755' if member.mode & 0o111 else '100644'
            files[name] = (mode, git_id('blob', path.read_bytes()))
        actual = tree_id(files).hex()
        if actual != TREE:
            raise ValueError(f'Unexpected v4.0 Git tree {actual}')
        os.rename(tmp, DEST)
        print(f'Verified {len(files)} files from microsoft/MS-DOS {COMMIT} in {DEST}')


def verify():
    # The pinned directory contains only regular non-executable Git blobs.
    files = {p.relative_to(DEST).as_posix(): ('100644', git_id('blob', p.read_bytes()))
             for p in DEST.rglob('*') if p.is_file()}
    if tree_id(files).hex() != TREE:
        raise ValueError('MS-DOS 4.0 reference tree has changed')
    print(f'Verified {len(files)} MS-DOS 4.0 reference files')


if __name__ == '__main__':
    if sys.argv[1:] == ['--verify']:
        verify()
    else:
        extract(sys.argv[1])
