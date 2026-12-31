"""Validate core gates against unmodified, offline Wine 10.0 interface files."""
import hashlib
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from check_wine16 import ROOT, MODULES, compare, read_specs, read_gates

SOURCE = ROOT / 'third_party/wine-10.0'
HASHES = {
    'gdi': '3bd84b26a9d4b7aa91a9114d0a46dc13e4d6fcd71290120afdd9b7cfaffe76ab',
    'krnl386': '8d799b701d1cf16d4e882b5e354dc6e357056d4adcd83e629571dc4b33b02075',
    'user': 'd873fa88079c4f922cbba2fb3a75f40e2ff23b4d56434b0f4326169397539e32',
}


def check():
    for stem in MODULES.values():
        spec = SOURCE / 'dlls' / (stem + '.exe16') / (stem + '.exe16.spec')
        if hashlib.sha256(spec.read_bytes()).hexdigest() != HASHES[stem]:
            raise ValueError(f'Changed Wine input {spec}')
    specs, gates = read_specs(SOURCE), read_gates()
    stubs = []
    for key, (name, size) in gates.items():
        verdict = compare(name, size, specs.get(key))
        if verdict == 'stub':
            stubs.append(name)
        elif verdict not in ('alias', 'match', 'caller cleanup'):
            raise ValueError(f'{key} {name}: {verdict}')
    print(f'PASS Wine 10.0: {len(gates)} identities, {len(gates)-len(stubs)} cleanup checks. '
          f'Unchecked stub signatures: {stubs}')
    return specs, gates


if __name__ == '__main__':
    check()
