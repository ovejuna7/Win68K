"""Compare Win68K's core Win16 gates with a local Wine checkout (tested on wine-10.0).

Run python scripts/check_wine16.py [WINE_ROOT] [--imports PATH] [--ledger PATH].
The optional CSVs are for private coverage reports only. No Windows media needed.
Exit 1 for mismatches, 2 for unreadable inputs. A match checks neither semantics
nor the sizes of individual Win68K arguments, only the total callee cleanup.
"""
import argparse
import csv
import re
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MODULES = {"KERNEL": "krnl386", "USER": "user", "GDI": "gdi"}
WIDTH = {"word": 2, "s_word": 2, "ptr": 4, "str": 4, "segstr": 4, "segptr": 4, "long": 4}


def read_specs(root):
    specs = {}
    for module, stem in MODULES.items():
        path = root / "dlls" / (stem + ".exe16") / (stem + ".exe16.spec")
        for line in path.read_text(encoding="utf-8").splitlines():
            code, _, comment = line.partition("#")
            if not re.match(r"^\s*\d+\s", code):
                continue
            match = re.match(r"^\s*(\d+)\s+(\w+)\s+(?:-\S+\s+)*(\w+)\s*(?:\(([^)]*)\))?", code)
            if not match:
                raise ValueError(f"Unrecognized Wine entry in {path}: {line}")
            ordinal, kind, name, args = match.groups()
            key = module, int(ordinal)
            if key in specs:
                raise ValueError(f"Ambiguous Wine entry {key}")
            aliases = re.findall(r"\balso named (\w+)", comment, re.I)
            specs[key] = kind, name.upper(), args, [a.upper() for a in aliases]
    return specs


def read_imports():
    source = (ROOT / "src/x86/win16.c").read_text(encoding="utf-8")
    table = re.search(r"ne_imports\[NE_APIS\]\s*=\s*\{(.*?)\};", source, re.S)
    if not table:
        raise ValueError("Missing Win68K gate table")
    rows = re.findall(r'\{\s*"(\w+)"\s*,\s*"(\w+)"\s*,\s*(\d+)\s*,\s*(\d+)\s*\}', table[1])
    if not rows or len(rows) != table[1].count("{"):
        raise ValueError("Unrecognized Win68K gate")
    return rows


def read_gates():
    rows = read_imports()
    gates = {(m, int(o)): (name, int(size)) for m, name, o, size in rows if m in MODULES}
    if len(gates) != sum(m in MODULES for m, *_ in rows) or set(m for m, _ in gates) != set(MODULES):
        raise ValueError("Duplicate ordinal or missing core module")
    return gates


def compare(name, size, spec):
    if spec is None:
        return "missing"
    kind, wine_name, args, aliases = spec
    if name != wine_name and name not in aliases:
        return f"name differs from Wine {wine_name}"
    if kind == "stub":
        return "stub"
    if kind == "varargs" and name == "_WSPRINTF" and size == 0:
        return "caller cleanup"
    if kind != "pascal" or args is None:
        return f"unhandled Wine declaration {kind}"
    expected = sum(WIDTH[arg] for arg in args.split())
    if size != expected:
        return f"callee pops {size} bytes, Wine expects {expected}"
    return "alias" if name != wine_name else "match"


def inventory(path, field, specs):
    with path.open(encoding="utf-8-sig", newline="") as f:
        keys = {(r["module"], int(r[field])) for r in csv.DictReader(f) if r["module"] in MODULES}
    if not keys:
        raise ValueError(f"No core ordinals in {path}")
    counts = Counter(specs[key][0] if key in specs else "missing" for key in keys)
    print(f"{path.name} ({len(keys)} distinct core ordinals): {dict(sorted(counts.items()))}")
    for module, ordinal in sorted(keys - specs.keys()):
        print(f"  Missing {module}.{ordinal}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("wine", type=Path, nargs="?", default=ROOT / "third_party/wine-10.0")
    parser.add_argument("--imports", type=Path, help="Optional retail panel imports.csv")
    parser.add_argument("--ledger", type=Path, help="Optional historical win16-ledger.csv")
    options = parser.parse_args()
    try:
        specs, gates = read_specs(options.wine), read_gates()
        counts = Counter()
        for key, (name, size) in sorted(gates.items()):
            result = compare(name, size, specs.get(key))
            if result != "match":
                print(f"{key[0]}.{key[1]} {name}: {result}")
            counts[result if result in ("match", "alias", "caller cleanup", "stub") else "mismatch"] += 1
        print(f"Win68K ({len(gates)} core bindings): {dict(sorted(counts.items()))}")
        if options.imports:
            inventory(options.imports, "target", specs)
        if options.ledger:
            inventory(options.ledger, "ordinal", specs)
        return int(bool(counts["mismatch"]))
    except (OSError, ValueError, KeyError, csv.Error) as error:
        parser.error(str(error))


if __name__ == "__main__":
    raise SystemExit(main())
