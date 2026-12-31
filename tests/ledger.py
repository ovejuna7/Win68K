"""Reconstruct coverage from evidence in a scratch directory and test resume."""
from contextlib import redirect_stdout
import csv, io, sys, tempfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'scripts'))
import win16_ledger as ledger

def require(ok):
    if not ok: raise ValueError('Ledger integrity failure')

def index(path):
    with path.open(newline='') as src:
        return {(r['module'],r['ordinal']):r for r in csv.DictReader(src)}

if __name__=='__main__':
    logs=root/'out/m82'
    host=logs/'services.log'
    gates=logs/'gates.txt'
    with tempfile.TemporaryDirectory(dir=logs) as d,redirect_stdout(io.StringIO()):
        tmp=Path(d)/'coverage.csv'
        ledger.merge([],None,tmp)
        initial=index(tmp)
        require(len(initial)==len(ledger.check()[0]) and all(r['state'] in ('unbound','diagnostic') for r in initial.values()))
        ledger.merge([host],gates,tmp)
        fresh=index(tmp)
        require(len(fresh)==len(ledger.check()[0]) and all(r['state']=='partial' for r in fresh.values() if r['alpha8_binding']))
        live=index(logs/'wine-ledger.csv')
        for k,row in fresh.items():
            for field in ('binding','state','host_test','mame_workloads','behavior_evidence'):
                require(row[field]==live[k][field])
        baseline=tmp.read_bytes()
        ledger.merge([host],gates,tmp)
        require(tmp.read_bytes()==baseline)
        bad=Path(d)/'bad.txt'
        bad.write_text('incomplete\n')
        for args in (([bad],None),([host],bad)):
            try: ledger.merge(*args,tmp)
            except ValueError: pass
            else: raise ValueError('Incomplete evidence accepted')
            require(tmp.read_bytes()==baseline)
        rows=list(fresh.values())
        rows[0]['dependency']='preserve manual review'
        with tmp.open('w',newline='') as dst:
            writer=csv.DictWriter(dst,list(rows[0]))
            writer.writeheader()
            writer.writerows(rows)
        ledger.merge([],None,tmp)
        require(list(index(tmp).values())[0]['dependency']=='preserve manual review')
    print('PASS seed, Wine slots, live evidence, original 21, idempotence, rejected partial logs and resume')
