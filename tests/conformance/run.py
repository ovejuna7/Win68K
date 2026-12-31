"""Run after building the pinned CMake conformance target."""
from pathlib import Path
import contextlib, json, sys
sys.path.insert(0, str(Path(__file__).resolve().parent))
from build import build, compile_probes
from pin import pins
from sweep import sweep

def check():
    if pins() != json.loads((build/'host-inputs.json').read_text()):
        raise ValueError('Conformance sources changed. Rebuild the host before comparing.')

if __name__ == '__main__':
    check()
    with (build/'compile.txt').open('w') as log, contextlib.redirect_stdout(log):
        compile_probes()
    result = sweep()
    check()
    sys.exit(result)
